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
#include <memory/vaddr.h>
#include <memory/paddr.h>

#define PTE_V   0x1
#define PTE_PPN(pte) ((pte) >> 10)

void IRingBufPrint();

int isa_mmu_check(vaddr_t vaddr, int len, int type){
      uint32_t mode = cpu.csr.satp >> 31;   // RV32: MODE 在 bit31

  if (mode == 0) {
    return MMU_DIRECT;
  }
  else {
    return MMU_TRANSLATE;
  }
}

paddr_t isa_mmu_translate(vaddr_t vaddr, int len, int type) {
    uint32_t vpn1   = (vaddr >> 22) & 0x3ff;
  uint32_t vpn0   = (vaddr >> 12) & 0x3ff;
  uint32_t offset =  vaddr & 0xfff;

  // 页目录基地址
  paddr_t pd_base = (cpu.csr.satp & 0x003fffff) << 12;

  // PDE
  paddr_t pde_addr = pd_base + vpn1 * 4;
  uint32_t pde = paddr_read(pde_addr, 4);
  if (!(pde & PTE_V)){
    Log("MMU FAIL: vaddr = %x", vaddr);
    Log("satp = %x", cpu.csr.satp);
    //Log("mscratch = %x", cpu.csr.mscratch);
    Log("pc=%08x s8=%08x s3=%08x a0=%08x",
    cpu.pc,
    cpu.gpr[24],
    cpu.gpr[19],
    cpu.gpr[10]);
    IFDEF(CONFIG_ITRACE, IRingBufPrint());
    //panic("MMUWRONG pde & PTE_V == 0");
  }
  assert(pde & PTE_V);

  // PTE
  paddr_t pt_base = PTE_PPN(pde) << 12;
  paddr_t pte_addr = pt_base + vpn0 * 4;
  uint32_t pte = paddr_read(pte_addr, 4);

 if (!(pte & PTE_V)){
    Log("MMU FAIL: vaddr = %x", vaddr);
Log("satp = %x", cpu.csr.satp);
Log("mscratch = %x", cpu.csr.mscratch);
Log("VPN1=%d VPN0=%d pte=%x", vpn1,vpn0, pte);
Log("read pte @ paddr=%08x", pte_addr);
Log("pc=%08x s8=%08x s3=%08x a0=%08x",
    cpu.pc,
    cpu.gpr[24],
    cpu.gpr[19],
    cpu.gpr[10]);
    IFDEF(CONFIG_ITRACE, IRingBufPrint());
    //panic("MMUWRONG pte & PTE_V == 0");
  }
  assert(pte & PTE_V);

  // 最终物理地址
  paddr_t pa = (PTE_PPN(pte) << 12) | offset;
  return pa;
}
