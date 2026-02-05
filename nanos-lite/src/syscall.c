#include <common.h>
#include <proc.h>
#include "syscall.h"

int fs_open(const char *pathname, int flags, int mode);
size_t fs_read(int fd, void *buf, size_t len);
size_t fs_write(int fd, const void *buf, size_t len);
size_t fs_lseek(int fd, size_t offset, int whence);
int fs_close(int fd);
int mm_brk(uintptr_t brk);

struct timeval {
  long tv_sec;   // 秒
  long tv_usec;  // 微秒
};

void naive_uload(PCB *pcb, const char *filename);
extern PCB *current;
bool context_uload(PCB *pcb, const char *filename,
                   char *const argv[], char *const envp[]);
                   void switch_boot_pcb() ;


void do_syscall(Context *c) {
  //assert(!ienabled());
  uintptr_t a[4];
  a[0] = c->GPR1;
  a[1] = c->GPR2;
  a[2] = c->GPR3;
  a[3] = c->GPR4;
  // Log("SYSCALL: %d", a[0]);

  switch (a[0]) {
    case SYS_yield:
      yield();          // 主动让出 CPU
      c->GPRx = 0;      // 返回值写回 a0
      break;
    // case -1:
    //   yield();          // 主动让出 CPU
    //   c->GPRx = 0;      // 返回值写回 a0
    //   break;
    case SYS_exit:{
// halt(a[1]);

      context_uload(current, "/bin/nterm", NULL, NULL);

  // 切换 boot pcb（PA 中通常需要）
  switch_boot_pcb();

  // execve 不返回，强制调度
  yield();

  // exit 不应该返回
      panic("SYS_exit returned!");
      //halt(a[1]); 
      // 注意：halt() 通常是不会返回的，所以不需要设置 c->GPRx 的返回值
      break;

  }
// case SYS_write: {
//       int fd = (int)a[1];
//       const void *buf = (const void *)a[2];
//       size_t len = (size_t)a[3];
      
//       // 检查文件描述符：只处理 stdout (1) 和 stderr (2)
//       if (fd == 1 || fd == 2) {
//         const char *p = (const char *)buf;
//         // 循环将 buf 中的 len 字节通过 putch() 输出到串口
//         for (size_t i = 0; i < len; i++) {
//           putch(p[i]);
//         }
//         // 成功写入所有字节
//         c->GPRx = len; 
//       } else {
//         // 对于不支持的 fd，我们返回 0 或 -1 (通常是 -1 表示错误，但这里为了简化先返回 0)
//         c->GPRx = 0; 
//       }
//       break;
//     }

case SYS_brk: {
  uintptr_t brk = c->GPRx;

  // 调用内存管理逻辑
  int ret = mm_brk(brk);

  // a0 返回结果（0 成功）
  c->GPRx = ret;
  break;
    }

case SYS_open:
      c->GPRx = fs_open((const char *)a[1], a[2], a[3]);
      break;

    case SYS_read:
      c->GPRx = fs_read(a[1], (void *)a[2], a[3]);
      break;

    case SYS_write:
      c->GPRx = fs_write(a[1], (const void *)a[2], a[3]);
      break;

    case SYS_close:
      c->GPRx = fs_close(a[1]);
      break;

    case SYS_lseek:
      c->GPRx = fs_lseek(a[1], a[2], a[3]);
      break;

    case SYS_gettimeofday: {
      struct timeval *tv = (struct timeval *)a[1];

      if (tv != NULL) {
        AM_TIMER_UPTIME_T uptime;
        ioe_read(AM_TIMER_UPTIME, &uptime);

        tv->tv_sec  = uptime.us / 1000000;
        tv->tv_usec = uptime.us % 1000000;
      }

      c->GPRx = 0;  // 返回值
      break;
    }

    case SYS_execve: {
    // //Log("Test");
    // const char *filename = (const char *)a[1];
    // //Log("%s", filename);
    // naive_uload(current, filename);

    // // execve 不应该返回
    // panic("execve returned!");
    // break;
  const char *filename = (const char *)a[1];
  char *const *argv = (char *const *)a[2];
  char *const *envp = (char *const *)a[3];

  Log("SYSCALL-execve: %s, argv is %s", filename, argv[0]);
  // 用当前 PCB 原地加载新程序
  if (!context_uload(current, filename, argv, envp)){
    c->GPRx = -2;
    break;
  }

  // 切换 boot pcb（PA 中通常需要）
  switch_boot_pcb();

  // execve 不返回，强制调度
  yield();

  panic("SYS_execve returned");
  break;
  }

    default: panic("Unhandled syscall ID = %d", a[0]);
  }
  //assert(!ienabled());
}


