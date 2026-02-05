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
#define IRQ_TIMER 0x80000007  // for riscv32



word_t isa_raise_intr(word_t NO, vaddr_t epc) {

  cpu.csr.mcause = NO;
  cpu.csr.mepc   = epc;



  // 2. 将 mstatus.MIE (bit 3) 的值提取并保存到 mstatus.MPIE (bit 7)
  // 同时将 mstatus.MIE 置为 0 (关中断)
  // 提取 MIE 位 (bit 3)

  //Log("%x", NO);
    
  uint32_t mstatus = cpu.csr.mstatus;
  uint32_t mie = (mstatus >> 3) & 0x1;
  
  // 将 MPIE 位 (bit 7) 更新为之前的 MIE 值
  // 先将第 7 位清零，再将 mie 移到第 7 位写入
  mstatus = (mstatus & ~(1 << 7)) | (mie << 7);
  
  // 将 MIE 位 (bit 3) 清零
  mstatus = (mstatus & ~(1 << 3));
  //Log("isa_raise_intr set MIE=%x, MPIE=%x", (mstatus >> 3) & 0x1, (mstatus >> 7) & 0x1);
  // 3. 写回更新后的 mstatus
  cpu.csr.mstatus = mstatus;


  return cpu.csr.mtvec;
}

word_t isa_query_intr() {
  if (cpu.INTR) {
    cpu.INTR = false;
    return IRQ_TIMER;
  }
  return INTR_EMPTY;
}

word_t rtl_mret() {
  /* 按 RISC-V Spec:
     pc ← mepc
     mstatus ← 处理 MIE/MPP 的恢复
  */

  // // 1. 恢复 mstatus.MIE = mstatus.MPIE 
  // uint32_t mstatus = cpu.csr.mstatus; 
  // uint32_t MPIE = (mstatus >> 7) & 1; // mstatus[7] 
  // //uint32_t MPP = (mstatus >> 11) & 0x3; // mstatus[12:11] 
  // // 清除 MIE 
  // mstatus &= ~(1 << 3);// mstatus.MIE = 0 
  //  mstatus |= (MPIE << 3);// mstatus.MIE = MPIE 
  //   // 恢复 MPIE = 1 
  //   mstatus |= (1 << 7); 
  //   // MPP 必须清零（返回到 M-mode） 
  //   mstatus &= ~(3 << 11); // clear mstatus.MPP 
  //   cpu.csr.mstatus = mstatus; 
  //   // 2. pc ← mepc 
  //   return cpu.csr.mepc;





  // 1. 恢复 mstatus.MIE = mstatus.MPIE
  uint32_t mstatus = cpu.csr.mstatus;

  uint32_t MPIE = (mstatus >> 7) & 1;    // mstatus[7]
  //uint32_t MPP  = (mstatus >> 11) & 0x3; // mstatus[12:11]
  // 清除 MIE
  mstatus &= ~(1 << 3);      // mstatus.MIE = 0
  mstatus |=  (MPIE << 3);   // mstatus.MIE = MPIE
  // 恢复 MPIE = 1
  mstatus |= (1 << 7);
  // MPP 必须清零（返回到 M-mode）
  //mstatus &= ~(3 << 11);     // clear mstatus.MPP
  //Log("rtl_mret set MIE=%x, MPIE=%x", (mstatus >> 3) & 0x1, (mstatus >> 7) & 0x1);
  cpu.csr.mstatus = mstatus;
  //Log("Ent mret, prev MPIE is %d, mstatus is %x", MPIE, mstatus);
  // 2. pc ← mepc

  return cpu.csr.mepc;
}
