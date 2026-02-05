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
#include <memory/paddr.h>

word_t vaddr_ifetch(vaddr_t addr, int len) {
    int mode = isa_mmu_check(addr, len, MEM_TYPE_IFETCH);

  if (mode == MMU_DIRECT) {
    return paddr_read(addr, len);
  }
  else if (mode == MMU_TRANSLATE) {
    paddr_t paddr = isa_mmu_translate(addr, len, MEM_TYPE_IFETCH);

    // if (paddr != addr){
    //   Log("Error in vaddrifetch");
    //   assert(0);
    // }

    return paddr_read(paddr, len);
  }
  else {
    panic("MMU check failed in vaddr_ifetch");
  }
}

word_t vaddr_read(vaddr_t addr, int len) {
  int mode = isa_mmu_check(addr, len, MEM_TYPE_READ);

  if (mode == MMU_DIRECT) {
    return paddr_read(addr, len);
  }
  else {
  paddr_t pa = isa_mmu_translate(addr, len, MEM_TYPE_READ);

    // if (pa != addr){
    //   Log("Error in vaddread");
    //   assert(0);
    // }

  return paddr_read(pa, len);
  }
}

void vaddr_write(vaddr_t addr, int len, word_t data) {
    int mode = isa_mmu_check(addr, len, MEM_TYPE_WRITE);

  if (mode == MMU_DIRECT) {
    paddr_write(addr, len, data);
  }
  else if (mode == MMU_TRANSLATE) {
    paddr_t paddr = isa_mmu_translate(addr, len, MEM_TYPE_WRITE);

    //     if (paddr != addr){
    //   Log("Error in vaddrwrite");
    //   assert(0);
    // }

    paddr_write(paddr, len, data);
  }
  else {
    panic("MMU check failed in vaddr_write");
  }
}
