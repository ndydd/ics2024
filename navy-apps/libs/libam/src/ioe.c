#include <am.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

#define LENGTH(arr) (sizeof(arr) / sizeof(arr[0]))

static void panic(const char *s) {
  printf("Panic: %s\n", s);
  exit(1);
}
#include <string.h>

// 按照 amdev.h 中的顺序排列，这样索引直接对应 KeyCode
static const char *keyname[] = {
  "NONE", "ESCAPE", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12",
  "GRAVE", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "MINUS", "EQUALS", "BACKSPACE",
  "TAB", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "LBRACKET", "RBRACKET", "BACKSLASH",
  "CAPSLOCK", "A", "S", "D", "F", "G", "H", "J", "K", "L", "SEMICOLON", "APOSTROPHE", "RETURN",
  "LSHIFT", "Z", "X", "C", "V", "B", "N", "M", "COMMA", "PERIOD", "SLASH", "RSHIFT",
  "LCTRL", "LALT", "SPACE", "RALT", "RCTRL", "UP", "DOWN", "LEFT", "RIGHT", "INSERT", "DELETE",
  "HOME", "END", "PAGEUP", "PAGEDOWN",
};

static int find_key_code(const char *name) {
  for (int i = 0; i < LENGTH(keyname); i++) {
    if (strcmp(name, keyname[i]) == 0) return i;
  }
  return AM_KEY_NONE;
}

static int fb_fd = -1;
static int screen_w = 0, screen_h = 0;

void __am_timer_init();
void __am_gpu_init();
void __am_audio_init();
void __am_input_keybrd(AM_INPUT_KEYBRD_T *);
void __am_timer_rtc(AM_TIMER_RTC_T *);
void __am_timer_uptime(AM_TIMER_UPTIME_T *);
void __am_gpu_config(AM_GPU_CONFIG_T *);
void __am_gpu_status(AM_GPU_STATUS_T *);
void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *);
void __am_audio_config(AM_AUDIO_CONFIG_T *);
void __am_audio_ctrl(AM_AUDIO_CTRL_T *);
void __am_audio_status(AM_AUDIO_STATUS_T *);
void __am_audio_play(AM_AUDIO_PLAY_T *);
void __am_disk_config(AM_DISK_CONFIG_T *cfg);
void __am_disk_status(AM_DISK_STATUS_T *stat);
void __am_disk_blkio(AM_DISK_BLKIO_T *io);

static void __am_timer_config(AM_TIMER_CONFIG_T *cfg) { cfg->present = true; cfg->has_rtc = true; }
static void __am_input_config(AM_INPUT_CONFIG_T *cfg) { cfg->present = true;  }
static void __am_uart_config(AM_UART_CONFIG_T *cfg)   { cfg->present = false; }
static void __am_net_config (AM_NET_CONFIG_T *cfg)    { cfg->present = false; }

typedef void (*handler_t)(void *buf);
static void *lut[128] = {
  [AM_TIMER_CONFIG] = __am_timer_config,
  [AM_TIMER_RTC   ] = __am_timer_rtc,
  [AM_TIMER_UPTIME] = __am_timer_uptime,
  [AM_INPUT_CONFIG] = __am_input_config,
  [AM_INPUT_KEYBRD] = __am_input_keybrd,
  [AM_GPU_CONFIG  ] = __am_gpu_config,
  [AM_GPU_FBDRAW  ] = __am_gpu_fbdraw,
  [AM_GPU_STATUS  ] = __am_gpu_status,
  [AM_UART_CONFIG ] = __am_uart_config,
  [AM_AUDIO_CONFIG] = __am_audio_config,
  [AM_AUDIO_CTRL  ] = __am_audio_ctrl,
  [AM_AUDIO_STATUS] = __am_audio_status,
  [AM_AUDIO_PLAY  ] = __am_audio_play,
  [AM_DISK_CONFIG ] = __am_disk_config,
  [AM_DISK_STATUS ] = __am_disk_status,
  [AM_DISK_BLKIO  ] = __am_disk_blkio,
  [AM_NET_CONFIG  ] = __am_net_config,
};

static void fail(void *buf) { panic("access nonexist register"); }

bool ioe_init() {
  for (int i = 0; i < LENGTH(lut); i++)
    if (!lut[i]) lut[i] = fail;
  __am_gpu_init();
  __am_timer_init();
  __am_audio_init();
  return true;
}

void ioe_read (int reg, void *buf) { ((handler_t)lut[reg])(buf); }
void ioe_write(int reg, void *buf) { ((handler_t)lut[reg])(buf); }

#define AUDIO_FREQ_ADDR      (AUDIO_ADDR + 0x00)
#define AUDIO_CHANNELS_ADDR  (AUDIO_ADDR + 0x04)
#define AUDIO_SAMPLES_ADDR   (AUDIO_ADDR + 0x08)
#define AUDIO_SBUF_SIZE_ADDR (AUDIO_ADDR + 0x0c)
#define AUDIO_INIT_ADDR      (AUDIO_ADDR + 0x10)
#define AUDIO_COUNT_ADDR     (AUDIO_ADDR + 0x14)

void __am_audio_init() {
}

void __am_audio_config(AM_AUDIO_CONFIG_T *cfg) {
  cfg->present = false;
}

void __am_audio_ctrl(AM_AUDIO_CTRL_T *ctrl) {
}

void __am_audio_status(AM_AUDIO_STATUS_T *stat) {
  stat->count = 0;
}

void __am_audio_play(AM_AUDIO_PLAY_T *ctl) {
}

void __am_disk_config(AM_DISK_CONFIG_T *cfg) {
  cfg->present = false;
}

void __am_disk_status(AM_DISK_STATUS_T *stat) {
}

void __am_disk_blkio(AM_DISK_BLKIO_T *io) {
}

void __am_gpu_init() {
  // 解析屏幕信息
  FILE *fp = fopen("/proc/dispinfo", "r");
  if (fp) {
    fscanf(fp, "WIDTH : %d\nHEIGHT : %d", &screen_w, &screen_h);
    fclose(fp);
  }
  fb_fd = open("/dev/fb", O_RDWR);
}

void __am_gpu_config(AM_GPU_CONFIG_T *cfg) {
  *cfg = (AM_GPU_CONFIG_T) {
    .present = true, .has_accel = false,
    .width = screen_w, .height = screen_h,
    .vmemsz = screen_w * screen_h * sizeof(uint32_t)
  };
}

void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl) {

  if (ctl->pixels == NULL || ctl->w == 0 || ctl->h == 0) return;
  
  uint32_t *pixels = (uint32_t *)ctl->pixels;
  for (int v = 0; v < ctl->h; v++) {
    // 计算每一行在 framebuffer 中的偏移量 (y + v) * screen_w + x
    off_t offset = ((ctl->y + v) * screen_w + ctl->x) * sizeof(uint32_t);
    lseek(fb_fd, offset, SEEK_SET);
    write(fb_fd, pixels + v * ctl->w, ctl->w * sizeof(uint32_t));
  }
  
  if (ctl->sync) {
    // Navy 约定：向 /dev/fb 写入同步信号（具体取决于 NDL 实现，通常是调用系统调用）
  }
}

void __am_gpu_status(AM_GPU_STATUS_T *status) {
  status->ready = true;
}

// void __am_input_keybrd(AM_INPUT_KEYBRD_T *kbd) {
//   char buf[64];
//   int fd = open("/dev/events", O_RDONLY);
//   int n = read(fd, buf, sizeof(buf) - 1);
//   if (n > 0) {
//     buf[n] = '\0';
//     char tag[3], name[32];
//     if (sscanf(buf, "%s %s", tag, name) == 2) {
//       kbd->keydown = (strcmp(tag, "kd") == 0);
//       kbd->keycode = find_key_code(name);
//     } else {
//       kbd->keycode = AM_KEY_NONE;
//     }
//   } else {
//     kbd->keycode = AM_KEY_NONE;
//   }
//   close(fd);
// }

static int ev_fd = -1;

void __am_input_keybrd(AM_INPUT_KEYBRD_T *kbd) {
  // 1. 默认状态：没有按键动作

  kbd->keydown = false;
  kbd->keycode = AM_KEY_NONE;

  char buf[64];
  int fd = open("/dev/events", O_RDONLY | O_NONBLOCK);
  if (fd < 0) return;

  int n = read(fd, buf, sizeof(buf) - 1);
  if (n > 0) {
    char tag[3], name[32];
    if (sscanf(buf, "%s %s", tag, name) == 2) {
      // 2. 只有读到事件时，才更新 keycode 和 keydown
      kbd->keycode = find_key_code(name);
      kbd->keydown = (tag[1] == 'd'); 
    }
  }
  close(fd);

}

#include <sys/time.h>

static uint64_t boot_time = 0;

static uint64_t get_us() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return (uint64_t)tv.tv_sec * 1000000 + tv.tv_usec;
}

void __am_timer_init() {
  boot_time = get_us();
   setvbuf(stdout, NULL, _IONBF, 0);
}

void __am_timer_uptime(AM_TIMER_UPTIME_T *uptime) {
  uptime->us = get_us() - boot_time;
}

void __am_timer_rtc(AM_TIMER_RTC_T *rtc) {
  // Navy 简单实现可以固定为 1970-01-01
  rtc->second = 0; rtc->minute = 0; rtc->hour = 0;
  rtc->day = 1; rtc->month = 1; rtc->year = 1900;
}

