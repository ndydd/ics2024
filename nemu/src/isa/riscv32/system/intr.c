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




word_t isa_raise_intr(word_t NO, vaddr_t epc) {
  /* TODO: Trigger an interrupt/exception with ``NO''.
   * Then return the address of the interrupt/exception vector.
   */
    // 设置异常原因
  cpu.csr.mcause = NO;

  // mepc 保存 “触发异常的指令地址”
  cpu.csr.mepc = epc;

  // 返回异常向量入口地址
  return cpu.csr.mtvec;
}

word_t isa_query_intr() {
  return INTR_EMPTY;
}

word_t rtl_mret() {
  /* 按 RISC-V Spec:
     pc ← mepc
     mstatus ← 处理 MIE/MPP 的恢复
  */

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
  mstatus &= ~(3 << 11);     // clear mstatus.MPP

  cpu.csr.mstatus = mstatus;

  // 2. pc ← mepc
  return cpu.csr.mepc;
}
