#include <nterm.h>
#include <stdarg.h>
#include <unistd.h>
#include <SDL.h>
#include <sys/wait.h>

char handle_key(SDL_Event *ev);

#include <fcntl.h>
#include <unistd.h>

static bool cmd_exist(const char *cmd) {
  char path[64];
  snprintf(path, sizeof(path), "/bin/%s", cmd);

  int fd = open(path, 0, 0);
  if (fd < 0) return false;

  close(fd);
  return true;
}

static void sh_printf(const char *format, ...) {
  static char buf[256] = {};
  va_list ap;
  va_start(ap, format);
  int len = vsnprintf(buf, 256, format, ap);
  va_end(ap);
  term->write(buf, len);
}

static void sh_banner() {
  sh_printf("Built-in Shell in NTerm (NJU Terminal)\n\n");
}

static void sh_prompt() {
  sh_printf("sh> ");
}

static void sh_handle_cmd(const char *cmd) {
  if (cmd == NULL || cmd[0] == '\0') return;

  // 1. 拆分命令行
  char buf[256];
  strncpy(buf, cmd, sizeof(buf));
  buf[sizeof(buf) - 1] = '\0';
    char *nl = strchr(buf, '\n');
  if (nl) *nl = '\0';

  char *argv[32];
  int argc = 0;

  char *token = strtok(buf, " ");
  while (token && argc < 31) {
    argv[argc++] = token;
    token = strtok(NULL, " ");
  }
  argv[argc] = NULL;

  if (argc == 0) return;

  if (!cmd_exist(argv[0])) {
  sh_printf("command not found: %s\n", argv[0]);
    return;
  }

  printf("commend: \n");
  for (int i = 0; i < argc; i++){
    printf("%s ", argv[i]);
  }
  printf("\n");

  // 直接用 execvp，让 libc 根据 PATH 查找
  execvp(argv[0], argv);

  // execvp 返回说明失败
  sh_printf("command not found: %s\n", argv[0]);

  // // 2. 设置 PATH（overwrite = 0）
  // setenv("PATH", "/bin", 0);
  // // 3. 直接 exec（不 fork）
  // execvp(argv[0], argv);
  // // 4. exec 失败才会走到这里
  // //sh_printf("command not found: %s\n", argv[0]);
}

void builtin_sh_run() {
  sh_banner();
  sh_prompt();

  while (1) {
    SDL_Event ev;
    if (SDL_PollEvent(&ev)) {
      if (ev.type == SDL_KEYUP || ev.type == SDL_KEYDOWN) {
        const char *res = term->keypress(handle_key(&ev));
        if (res) {
          sh_handle_cmd(res);
          sh_prompt();
        }
      }
    }
    refresh_terminal();
  }
}
