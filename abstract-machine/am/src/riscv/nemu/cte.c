#include <am.h>
#include <riscv/riscv.h>
#include <klib.h>

static Context* (*user_handler)(Event, Context*) = NULL;
void __am_get_cur_as(Context *c);
void __am_switch(Context *c);

Context* __am_irq_handle(Context *c) {
  // uintptr_t gpr10, mepc;
  // asm volatile ("mv %0, x10" : "=r" (gpr10));
  // asm volatile("csrr %0, mepc" : "=r"(mepc));
  // printf("IRQ: a0=%x mepc=%x\n", gpr10, mepc);
  assert(!ienabled());
  //if (c->pdir != NULL)

  // printf("Enter irq\n");
  //printf("mscratch1=%x\n", tmp1+((16 + 5) * 8));

    __am_get_cur_as(c);

  if (user_handler) {
    Event ev = {0};
    uint32_t mcause = c->mcause;
    uint32_t code   = mcause & 0x7fffffff;  // low bits
    uint32_t intr   = mcause >> 31;         // high bit = interrupt?
    if (intr) {
      // ---------------- Interrupts ----------------
      switch (code) {
        case 7:    // Machine timer interrupt
          ev.event = EVENT_IRQ_TIMER;
          break;

        default:
          ev.event = EVENT_ERROR;
          break;
      }
    }
    else {
      // ---------------- Exceptions ----------------
      switch (code) {
        case 11:   // ECALL from M-mode (ecall)
          ev.event = EVENT_SYSCALL;
          c->mepc += 4;
          break;
        case 8:    // ECALL from U-mode (if needed)
          ev.event = EVENT_YIELD;
          // ecall 返回需要 PC+4
          c->mepc += 4;
          break;

        default:
          ev.event = EVENT_ERROR;
          break;
      }
    }
    c = user_handler(ev, c);
    assert(c != NULL);
    assert(!ienabled());
  //   uintptr_t val = (uintptr_t)c;
  //     asm volatile (
  //   "mv s0, %0"
  //   :
  //   : "r"(val)
  //   : "s0"
  // );
  }
  if (c->pdir != NULL){

    __am_switch(c);
  }
  // printf("new c mode is %d\n", c->np);
  // printf("before return: mepc=%x sp=%x\n", c->mepc, c->gpr[2]);
  // printf("irq return\n");
  return c;
}

extern void __am_asm_trap(void);

bool cte_init(Context*(*handler)(Event, Context*)) {
  // initialize exception entry
  asm volatile("csrw mtvec, %0" : : "r"(__am_asm_trap));

  asm volatile("csrw mscratch, zero");

  // register event handler
  user_handler = handler;
  return true;
}

Context *kcontext(Area kstack, void (*entry)(void *), void *arg) {
  Context *c = (Context *)(kstack.end - sizeof(Context));
  // 清零整个 Context
  memset(c, 0, sizeof(Context));

  // 设置入口地址
  c->mepc = (uintptr_t)entry;

  // 设置参数：a0 = arg
  c->gpr[10] = (uintptr_t)arg;   // a0

  // 设置栈指针（sp）
  c->gpr[2] = (uintptr_t)kstack.end;

  c->np = KERNEL; 


  // 允许中断（MIE = 1）
  // mstatus 的 MIE 位是 bit 3
  c->pdir = NULL;
  c->mstatus = (1 << 7);
  //printf("k set MPIE=1\n");
  //c->mstatus = 0x1800;  // MPIE=1, MPP=M-mode（常用写法）

  return c;
}

void yield() {
#ifdef __riscv_e
  asm volatile("li a5, -1; ecall");
#else
  asm volatile("li a7, -1; ecall");
#endif
}

bool ienabled() {
  uintptr_t mstatus;
  asm volatile("csrr %0, mstatus" : "=r"(mstatus));
  return (mstatus & (1 << 3)) != 0;  // MIE 位
}

void iset(bool enable) {
  if (enable) {
    //printf("iset MIE=1\n");
    asm volatile("csrsi mstatus, 8");  // 设置 MIE
  } else {
    //printf("iset MIE=0\n");
    asm volatile("csrci mstatus, 8");  // 清除 MIE
  }
}
