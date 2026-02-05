#include <am.h>
#include <nemu.h>
#include <klib.h>

#define PTE_PPN_SHIFT 10


static AddrSpace kas = {};
void* (*pgalloc_usr)(int) = NULL;
static void (*pgfree_usr)(void*) = NULL;
static int vme_enable = 0;

static Area segments[] = {      // Kernel memory mappings
  NEMU_PADDR_SPACE
};

#define USER_SPACE RANGE(0x40000000, 0x80000000)

static inline void set_satp(void *pdir) {
  uintptr_t mode = 1ul << (__riscv_xlen - 1);
  asm volatile("csrw satp, %0" : : "r"(mode | ((uintptr_t)pdir >> 12)));
}

static inline uintptr_t get_satp() {
  uintptr_t satp;
  asm volatile("csrr %0, satp" : "=r"(satp));
  return satp << 12;
}

bool vme_init(void* (*pgalloc_f)(int), void (*pgfree_f)(void*)) {
  pgalloc_usr = pgalloc_f;
  pgfree_usr = pgfree_f;

  kas.ptr = pgalloc_f(PGSIZE);

  int i;
  for (i = 0; i < LENGTH(segments); i ++) {
    void *va = segments[i].start;
    for (; va < segments[i].end; va += PGSIZE) {
      map(&kas, va, va, 0);
    }
  }

  set_satp(kas.ptr);
  vme_enable = 1;

  return true;
}

void protect(AddrSpace *as) {
  PTE *updir = (PTE*)(pgalloc_usr(PGSIZE));
  as->ptr = updir;
  as->area = USER_SPACE;
  as->pgsize = PGSIZE;
  // map kernel space
  memcpy(updir, kas.ptr, PGSIZE);
}

void unprotect(AddrSpace *as) {
}

void __am_get_cur_as(Context *c) {
  c->pdir = (vme_enable ? (void *)get_satp() : NULL);
  //printf("Get satp: %x\n", c->pdir);
}

void __am_switch(Context *c) {
  if (vme_enable && c->pdir != NULL) {
    set_satp(c->pdir);
    //printf("Set satp: %x\n", c->pdir);
  }
}

void map(AddrSpace *as, void *va, void *pa, int prot) {
  uintptr_t vaddr = (uintptr_t)va;
  uintptr_t paddr = (uintptr_t)pa;
  //assert(vaddr == paddr);
  // Sv32: 10 bits + 10 bits
  int vpn1 = (vaddr >> 22) & 0x3ff;
  int vpn0 = (vaddr >> 12) & 0x3ff;

  PTE *pgdir = (PTE *)as->ptr;

  // 一级页表项
  PTE pde = pgdir[vpn1];

  PTE *pgtab = NULL;

  if (!(pde & PTE_V)) {
    // 申请二级页表
    // pgtab = (PTE *)pgalloc_usr(1);
    // memset(pgtab, 0, PGSIZE);


    pgtab = (PTE *)pgalloc_usr(PGSIZE);
    memset(pgtab, 0, PGSIZE);


    // 填写一级页表项
    pgdir[vpn1] =
      ((uintptr_t)pgtab >> 12) << PTE_PPN_SHIFT | PTE_V;
  } else {
    // 已存在二级页表
    pgtab = (PTE *)(((pde >> PTE_PPN_SHIFT) << 12));
  }

  // 填写二级页表项（叶子 PTE）
  pgtab[vpn0] =
    ((paddr >> 12) << PTE_PPN_SHIFT) |
    PTE_V | PTE_R | PTE_W | PTE_X;  

    // if ((uintptr_t)va < 0x40190000){

    // printf("map va=%x pa=%x root = %x\n",va, pa,as->ptr);
    // printf("VPN1=%d\n", vpn1);
    // }
    // if (((uintptr_t)pa & 0xfff) != 0){
    // printf("map va=%x pa=%x\n", va, pa);
    // assert(((uintptr_t)pa & 0xfff) == 0);

    // }
    // if ((uintptr_t)va == 0x40013000){
    //   printf("map va=%x pa=%x\n", va, pa);
    // }

}

Context *ucontext(AddrSpace *as, Area kstack, void *entry) {
  Context *c = (Context *)ROUNDDOWN((kstack.end - sizeof(Context)), PGSIZE);
  memset(c, 0, sizeof(Context));
  
  c->mepc = (uintptr_t)entry;
  c->pdir = as->ptr;
  printf("ucontext start:%x, end:%x\n", (uintptr_t)(c), (uintptr_t)c+sizeof(Context));
  //c->pdir = &kas;

  //c->gpr[2] = (uintptr_t)as->area.end;   // 或 ustack.end

  // 4. 标记这是用户态 Context

  c->np = USER;

  // asm volatile("csrw mscratch, %0" :: "r"(kstack.end));
  // printf("kstack end is %x\n", kstack.end);

  c->mstatus = (1 << 7);
  //printf("u set MPIE=1\n");
  //c->mstatus = (1 << 7) | (0 << 11);
  //c->mstatus = 0;
  //asm volatile("csrw mscratch, %0" :: "r"(kstack.end));
  //printf("ucontext mscratch=%x\n", kstack.end);

  return c;
}
