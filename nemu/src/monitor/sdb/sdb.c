/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <isa.h>
#include <cpu/cpu.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "sdb.h"
#include <memory/vaddr.h>

void init_regex();
static int is_batch_mode = false;

///////////////////////////////////////////////////////////////////////////////////////////
//watchpoint.c
///////////////////////////////////////////////////////////////////////////////////////////
static WP *head = NULL, *free_ = NULL;
#define NR_WP 32
static WP wp_pool[NR_WP] = {};
static WP* new_wp() {
  if (free_ == NULL) {
    panic("No free watchpoint available!");
  }

  WP *wp = free_;
  free_ = free_->next;

  wp->next = NULL;
  return wp;
}

static void free_wp(int NO) {
  WP **p = &head;
  while (*p != NULL) {
    if ((*p)->NO == NO) {
      WP *wp = *p;
      *p = wp->next;

      wp->next = free_;
      free_ = wp;

      return;
    }
    p = &((*p)->next);
  }
  printf("No watchpoint number %d\n", NO);
}

void watchpoint_display() {
  if (head == NULL) {
    printf("No watchpoints.\n");
    return;
  }

  for (WP *wp = head; wp != NULL; wp = wp->next) {
    printf("Watchpoint %d: expr = %s, value = 0x%x\n",
      wp->NO, wp->expr, wp->value);
  }
}

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
  }

  head = NULL;
  free_ = wp_pool;
}

bool check_watchpoint() {
  bool flag = false;
  bool success = true;

  for (WP *wp = head; wp != NULL; wp = wp->next) {
    word_t new_val = expr(wp->expr, &success);
    if (!success) {
      printf("Watchpoint %d: bad expression\n", wp->NO);
      continue;
    }

    if (new_val != wp->value) {
      flag = true;
      printf("Watchpoint %d triggered: %s\n", wp->NO, wp->expr);
      printf("Old value = 0x%x\n", wp->value);
      printf("New value = 0x%x\n", new_val);
      wp->value = new_val;
    }
  }

  return flag;
}
///////////////////////////////////////////////////////////////////////////////////////////
//end watchpoint.c
///////////////////////////////////////////////////////////////////////////////////////////



/* We use the `readline' library to provide more flexibility to read from stdin. */
static char* rl_gets() {
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(nemu) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}

static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}


static int cmd_q(char *args) {
  nemu_state.state = NEMU_QUIT;
  return -1;
}

static int cmd_help(char *args);
static int cmd_si(char *args);
static int cmd_info(char *args);
static int cmd_p(char *args);
static int cmd_x(char *args);
static int cmd_w(char *args);
static int cmd_d(char *args);

static struct {
  const char *name;
  const char *description;
  int (*handler) (char *);
} cmd_table [] = {
  { "help", "Display information about all supported commands", cmd_help },
  { "c", "Continue the execution of the program", cmd_c },
  { "q", "Exit NEMU", cmd_q },
  { "si", "Single step execution. si [N] executes N instructions (default N=1)", cmd_si },
  { "info", "Print program status. Usage: info r | info w", cmd_info },
  { "p", "Evaluate the expression EXPR. Usage: p EXPR", cmd_p },
  { "x", "Examine memory", cmd_x },
  { "w", "Set watchpoint", cmd_w },
  { "d", "Delete watchpoint", cmd_d },


  /* TODO: Add more commands */

};

static int cmd_si(char *args) {
  long N = 1; // N 的默认值为 1

  if (args != NULL) {
    // 尝试将参数解析为数字
    char *endptr;
    N = strtol(args, &endptr, 10);
    
    // 检查是否是有效的数字且 N > 0
    if (endptr == args || *endptr != '\0' || N <= 0) {
      Log("Invalid argument: '%s'. N must be a positive integer.", args);
      return 0;
    }
  }

  // 调用 cpu_exec() 执行 N 条指令
  cpu_exec(N);
  return 0;
}

#define NR_CMD ARRLEN(cmd_table)

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i ++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  }
  else {
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

static int cmd_info(char *args) {
  if (args == NULL) {
    printf("Usage: info r | info w\n");
    return 0;
  }

  if (strcmp(args, "r") == 0) {
    // 打印寄存器
    isa_reg_display();
    return 0;
  }
  else if (args[0] == 'r' && strlen(args) > 2){
    bool isSuccess = false;
    bool *isSuccessPtr = &isSuccess;
    word_t res = isa_reg_str2val(&args[2], isSuccessPtr);
    if (isSuccess){
      printf("%-3s: 0x%08x\n", &args[2], res);
      return 0;
    }
    else{
      printf("Unknown subcommand for info: %s\n", args);
      return 0;
    }
  }
  

  if (strcmp(args, "w") == 0) {
    // 打印 watchpoint 信息
    watchpoint_display();
    return 0;
  }

  printf("Unknown subcommand for info: %s\n", args);
  return 0;
}

static int cmd_p(char *args) {
  if (args == NULL) {
    printf("Usage: p EXPR\n");
    return 0;
  }

  bool success = true;
  word_t result = expr(args, &success);

  if (success) {
    printf("= %u (0x%08x)\n", result, result);
  } else {
    printf("Bad expression: %s\n", args);
  }

  return 0;
}

static int cmd_x(char *args) {
    if (args == NULL) {
        printf("Usage: x N EXPR\n");
        return 0;
    }

    // 取出第一个参数 N
    char *n_str = strtok(args, " ");
    if (n_str == NULL) {
        printf("Usage: x N EXPR\n");
        return 0;
    }

    int n = atoi(n_str);

    // 剩余部分是表达式
    char *expr_str = strtok(NULL, "");
    if (expr_str == NULL) {
        printf("Usage: x N EXPR\n");
        return 0;
    }

    bool success = true;
    word_t addr = expr(expr_str, &success);

    if (!success) {
        printf("Bad expression.\n");
        return 0;
    }

    // 输出内存
    for (int i = 0; i < n; i++) {
        word_t data = vaddr_read(addr, 4);
        printf("0x%08x: 0x%08x\n", addr, data);
        addr += 4;
    }

    return 0;
}

static int cmd_w(char *args) {
  if (args == NULL) {
    printf("Usage: w EXPR\n");
    return 0;
  }

  bool success = true;
  word_t val = expr(args, &success);
  if (!success) {
    printf("Invalid expression.\n");
    return 0;
  }

  WP *wp = new_wp();
  strcpy(wp->expr, args);
  wp->value = val;

  wp->next = head;
  head = wp;

  printf("Watchpoint %d set. expr=%s, value=0x%x\n",
         wp->NO, wp->expr, wp->value);

  return 0;
}

static int cmd_d(char *args) {
  if (args == NULL) {
    printf("Usage: d N\n");
    return 0;
  }

  int NO = atoi(args);
  free_wp(NO);

  return 0;
}


void sdb_set_batch_mode() {
  is_batch_mode = true;
}

void sdb_mainloop() {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  for (char *str; (str = rl_gets()) != NULL; ) {
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) { continue; }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef CONFIG_DEVICE
    extern void sdl_clear_event_queue();
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        if (cmd_table[i].handler(args) < 0) { return; }
        break;
      }
    }

    if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
  }
}

void init_sdb() {
  /* Compile the regular expressions. */
  init_regex();

  /* Initialize the watchpoint pool. */
  init_wp_pool();
}
