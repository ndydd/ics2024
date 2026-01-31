#include <am.h>
#include <riscv/riscv.h>
#include <klib.h>

static Context* (*user_handler)(Event, Context*) = NULL;

Context* __am_irq_handle(Context *c) {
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
  }

  return c;
}

extern void __am_asm_trap(void);

bool cte_init(Context*(*handler)(Event, Context*)) {
  // initialize exception entry
  asm volatile("csrw mtvec, %0" : : "r"(__am_asm_trap));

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

  // 允许中断（MIE = 1）
  // mstatus 的 MIE 位是 bit 3
  c->mstatus = 0x1800;  // MPIE=1, MPP=M-mode（常用写法）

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
    asm volatile("csrsi mstatus, 8");  // 设置 MIE
  } else {
    asm volatile("csrci mstatus, 8");  // 清除 MIE
  }
}
