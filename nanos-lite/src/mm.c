#include <memory.h>
#include <proc.h>

static void *pf = NULL;
extern PCB *current;

void* new_page(size_t nr_page) {
  void *ret = pf;
  memset(pf, 0, (nr_page * PGSIZE));
  //printf("Mem alloc:%x~%x\n", (uintptr_t)pf, (uintptr_t)pf + nr_page * PGSIZE);
  pf = (void *)((uintptr_t)pf + nr_page * PGSIZE);
  return ret;
}

#ifdef HAS_VME
static void* pg_alloc(int n) {
  // n 是字节数，保证是 PGSIZE 的整数倍
  int nr_page = n / PGSIZE;
  void *p = new_page(nr_page);
  assert(p != NULL);

  // 清零新分配的物理页
  //memset(p, 0, n);

  return p;
}
#endif

void free_page(void *p) {
  panic("not implement yet");
}

/* The brk() system call handler. */
int mm_brk(uintptr_t brk) {
  PCB *pcb = current;
  // printf("Enter mmbrk\n");
  // 不允许回收，只处理扩张
  if (brk <= pcb->max_brk) {
    return 0;
  }

  uintptr_t old_brk = pcb->max_brk;

  // printf("The oldbrk is %x, newbrk is %x\n", old_brk, brk);

  // 页对齐（map() 以页为单位）
  uintptr_t va_start = ROUNDUP(old_brk, PGSIZE);
  uintptr_t va_end   = ROUNDUP(brk, PGSIZE);

  for (uintptr_t va = va_start; va < va_end; va += PGSIZE) {
    void *pa = new_page(1);
    assert(pa != NULL);

    map(&pcb->as, (void *)va, pa, 1);
  }

  pcb->max_brk = brk;

  // assert(pcb->cp->mepc != 0);
//assert(pcb->cp->gpr[2] != 0);
   return 0;
}

void init_mm() {
  pf = (void *)ROUNDUP(heap.start, PGSIZE);
  Log("free physical pages starting from %x", pf);

#ifdef HAS_VME
  vme_init(pg_alloc, free_page);
#endif
}
