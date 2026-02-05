  #define concat_temp(x, y) x ## y
#define concat(x, y) concat_temp(x, y)
#define MAP(c, f) c(f)

#if __riscv_xlen == 32
#define LOAD  lw
#define STORE sw
#define XLEN  4
#else
#define LOAD  ld
#define STORE sd
#define XLEN  8
#endif

#define REGS_LO16(f) \
      f( 1)       f( 3) f( 4) f( 5) f( 6) f( 7) f( 8) f( 9) \
f(10) f(11) f(12) f(13) f(14) f(15)
#ifndef __riscv_e
#define REGS_HI16(f) \
                                    f(16) f(17) f(18) f(19) \
f(20) f(21) f(22) f(23) f(24) f(25) f(26) f(27) f(28) f(29) \
f(30) f(31)
#define NR_REGS 32
#else
#define REGS_HI16(f)
#define NR_REGS 16
#endif

#define REGS(f) REGS_LO16(f) REGS_HI16(f)

#define PUSH(n) STORE concat(x, n), (n * XLEN)(sp);
#define POP(n)  LOAD  concat(x, n), (n * XLEN)(sp);

#define CONTEXT_SIZE  ((NR_REGS + 5) * XLEN)

#define OFFSET_SP     ( 2 * XLEN)
#define OFFSET_CAUSE  ((NR_REGS + 0) * XLEN)
#define OFFSET_STATUS ((NR_REGS + 1) * XLEN)
#define OFFSET_EPC    ((NR_REGS + 2) * XLEN)
#define OFFSET_NP     ((NR_REGS + 3) * XLEN)

#define KERNEL 0
#define USER   1
.align 3
.globl __am_asm_trap
__am_asm_trap:
  # --- 用户栈 / 内核栈切换 ---
  csrrw sp, mscratch, sp     # sp <- ksp, mscratch <- old sp
  bnez  sp, save_context     # if ksp != 0, from USER
  csrr  sp, mscratch         # from KERNEL, restore sp

save_context:
  # 现在 sp 一定指向 内核栈

  addi sp, sp, -CONTEXT_SIZE

  # 保存通用寄存器
  MAP(REGS, PUSH)

  csrr t3, mscratch
  STORE t3, OFFSET_SP(sp)

  # 保存 CSR
  csrr t0, mcause
  csrr t1, mstatus
  csrr t2, mepc

  STORE t0, OFFSET_CAUSE(sp)
  STORE t1, OFFSET_STATUS(sp)
  STORE t2, OFFSET_EPC(sp)

  # --- 设置 c->np ---
  csrr t3, mscratch          # t3 = old sp
  lui t4, 0x80000
  bltu t3, t4, from_user
  li   t4, KERNEL
  j    set_np
from_user:
  li   t4, USER
set_np:
  STORE t4, OFFSET_NP(sp)   # np 紧跟在 Context 尾部


  # --- 支持 difftest ---
  li a0, (1 << 17)
  or t1, t1, a0
  csrw mstatus, t1

 csrw mscratch, zero

  # 调 C handler
  mv a0, sp
  call __am_irq_handle
  mv sp, a0




# --- 恢复 CSR ---
  LOAD t1, OFFSET_STATUS(sp)
  LOAD t2, OFFSET_EPC(sp)
  csrw mstatus, t1
  csrw mepc, t2

  # --- 关键：准备返回前的栈切换 ---
  LOAD t4, OFFSET_NP(sp)     # 读取 np
  
  bnez t4, to_user

to_kernel:
  # csrw mscratch, zero        # 目标是内核，mscratch 置 0
  MAP(REGS, POP)
  addi sp, sp, CONTEXT_SIZE
  mret

to_user:
  # 1. 将当前的内核栈顶(加上偏移后)保存回 mscratch，供下次进入时使用
  addi t0, sp, CONTEXT_SIZE
  csrw mscratch, t0
  
  # 2. 恢复通用寄存器
  MAP(REGS, POP)
  
  LOAD sp, OFFSET_SP(sp)     # 真正切换回用户栈
  mret