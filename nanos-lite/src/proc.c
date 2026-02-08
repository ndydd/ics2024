#include <proc.h>

#define MAX_NR_PROC 4

void *pf = NULL;
static int fg_pcb;


static PCB pcb[MAX_NR_PROC] __attribute__((used)) = {};
static PCB pcb_boot = {};
PCB *current = NULL;
void naive_uload(PCB *pcb, const char *filename);
uintptr_t loader(PCB *pcb, const char *filename);


void switch_boot_pcb() {
  current = &pcb_boot;
}

void context_kload(PCB *pcb, void (*entry)(void *), void *arg) {
  Area kstack = {
    .start = pcb->stack,
    .end   = pcb->stack + STACK_SIZE
  };
  //Log("Entry addr is %d", entry);
  pcb->cp = kcontext(kstack, entry, arg);
}


#define USER_STACK_SIZE   STACK_SIZE
#define USER_STACK_PAGES  (USER_STACK_SIZE / PGSIZE)

bool context_uload(PCB *pcb, const char *filename, char *const argv[], char *const envp[]) {
  protect(&pcb->as);
  uintptr_t entry = loader(pcb, filename);
  if (entry == 0) return false;
  // 1. 分配物理页并映射到用户虚拟空间
  void *ustack_pa = new_page(USER_STACK_PAGES);
  void *ustack_va_end = pcb->as.area.end;
  void *ustack_va_start = ustack_va_end - USER_STACK_PAGES * PGSIZE;
  void *ustack_kernel = new_page(USER_STACK_PAGES);
  for (int i = 0; i < USER_STACK_PAGES; i++) {
    map(&pcb->as, ustack_va_start + i * PGSIZE, ustack_pa + i * PGSIZE, 0);
  }

  for (int i = 0; i < USER_STACK_PAGES; i++) {
    map(&pcb->as, ustack_kernel + i * PGSIZE, ustack_kernel + i * PGSIZE, 0);
  }

  // 计算 PA 到 VA 的偏移：VA = PA - offset
  uintptr_t pa_va_offset = (uintptr_t)ustack_pa + USER_STACK_PAGES * PGSIZE - (uintptr_t)ustack_va_end;
  //pa_va_offset = 0;

  // 2. 统计参数数量
  int argc = 0; while (argv && argv[argc]) argc++;
  int envc = 0; while (envp && envp[envc]) envc++;

  // 3. 开始在物理页顶部准备数据 (cur_pa 是内核操作地址)
  uintptr_t cur_pa = (uintptr_t)ustack_pa + USER_STACK_PAGES * PGSIZE;

  // --- 第一步：拷贝字符串内容 ---
  // 先把字符串存进去，并记录它们在用户态的 VA 指针
  // 我们直接利用栈空间的一部分来临时存放这些 VA 指针，因为 argc/envc 通常很小
  uintptr_t temp_argv_va[argc];
  uintptr_t temp_envp_va[envc];

  for (int i = argc - 1; i >= 0; i--) {
    size_t len = strlen(argv[i]) + 1;
    cur_pa -= len;
    strcpy((char *)cur_pa, argv[i]);
    temp_argv_va[i] = cur_pa - pa_va_offset;
  }

  for (int i = envc - 1; i >= 0; i--) {
    size_t len = strlen(envp[i]) + 1;
    cur_pa -= len;
    strcpy((char *)cur_pa, envp[i]);
    temp_envp_va[i] = cur_pa - pa_va_offset;
  }

  // --- 第二步：对齐指针区域 ---
  cur_pa &= ~(sizeof(uintptr_t) - 1);

  // --- 第三步：压入指针数组 (NULL 结尾) ---
  // 压入 envp 数组
  cur_pa -= sizeof(uintptr_t);
  *(uintptr_t *)cur_pa = (uintptr_t)NULL;
  for (int i = envc - 1; i >= 0; i--) {
    cur_pa -= sizeof(uintptr_t);
    *(uintptr_t *)cur_pa = temp_envp_va[i];
  }

  // 压入 argv 数组
  cur_pa -= sizeof(uintptr_t);
  *(uintptr_t *)cur_pa = (uintptr_t)NULL;
  for (int i = argc - 1; i >= 0; i--) {
    cur_pa -= sizeof(uintptr_t);
    *(uintptr_t *)cur_pa = temp_argv_va[i];
  }

  // --- 第四步：压入 argc ---
  cur_pa -= sizeof(uintptr_t);
  *(uintptr_t *)cur_pa = (uintptr_t)argc;

  // --- 第五步：16 字节对齐 (RISC-V ABI) ---
  // 计算最终用户态的 SP (虚拟地址)
  uintptr_t vaddr_sp = cur_pa - pa_va_offset;
  vaddr_sp &= ~0xfL; // 向下对齐到 16 字节

  // 4. 初始化上下文
  Area ustack_area = { .start = ustack_kernel, .end = ustack_kernel + USER_STACK_SIZE };
  pcb->cp = ucontext(&pcb->as, ustack_area, (void *)entry);

  // 5. 设置寄存器
  pcb->cp->gpr[2] = vaddr_sp;    // sp
  pcb->cp->gpr[10] = vaddr_sp;   // a0 = argc 的位置 (或者按你的 crt0 要求设为 argc 本身)
  Log("Sp is %x, offset is %x, a0 is %x", vaddr_sp, pa_va_offset, pcb->cp->gpr[10]);

  return true;
}

// bool hcontext_uload(PCB *pcb, const char *filename,
//                    char *const argv[], char *const envp[]) {

//   // uintptr_t entry = loader(pcb, filename);

//   // pcb->cp = ucontext(
//   //   &pcb->as,
//   //   (Area){ .start = pcb->stack,
//   //           .end   = pcb->stack + STACK_SIZE },
//   //   (void *)entry
//   // );

//   // // -------- 构造用户栈参数 --------
//   // uintptr_t sp = (uintptr_t)heap.end;

//   // // 1. envp
//   // int envc = 0;
//   // while (envp && envp[envc]) envc++;

//   // uintptr_t *envp_ptrs = (uintptr_t *)(sp -= (envc + 1) * sizeof(uintptr_t));
//   // for (int i = 0; i < envc; i++) {
//   //   envp_ptrs[i] = (uintptr_t)envp[i];
//   // }
//   // envp_ptrs[envc] = 0;

//   // // 2. argv
//   // int argc = 0;
//   // while (argv && argv[argc]) argc++;

//   // uintptr_t *argv_ptrs = (uintptr_t *)(sp -= (argc + 1) * sizeof(uintptr_t));
//   // for (int i = 0; i < argc; i++) {
//   //   argv_ptrs[i] = (uintptr_t)argv[i];
//   // }
//   // argv_ptrs[argc] = 0;

//   // // 3. argc
//   // uintptr_t *argc_ptr = (uintptr_t *)(sp -= sizeof(uintptr_t));
//   // *argc_ptr = argc;

//   // // 把 argc 地址交给用户态
//   // pcb->cp->gpr[10] = (uintptr_t)argc_ptr;

//   // pcb->max_brk = (uintptr_t)heap.start;

//   /* 1. 加载 ELF（直接加载到物理内存） */
//   // printf("Not failed\n");
//   protect(&pcb->as);
//   uintptr_t entry = loader(pcb, filename);
//   if (entry == 0){
//     return false;
//   }
//   Log("Entry is %x", entry);

//   // /* 2. 分配用户栈（物理地址，32KB） */
//   // void *ustack = new_page(USER_STACK_PAGES);
//   // uintptr_t sp = (uintptr_t)ustack + USER_STACK_SIZE;


//   // Area ustack_area = {
//   //   .start = ustack,
//   //   .end   = (void *)((uintptr_t)ustack + USER_STACK_SIZE)
//   // };


// //   void *ustack = NULL;
// //   for (int i = 0; i < USER_STACK_PAGES; i++) {
// //   void *pa = new_page(1);
// //   map(&pcb->as,
// //       (void *)(pcb->as.area.end - (i + 1) * PGSIZE),
// //       pa,
// //       1);
// //     //Log("vstack is %x", pcb->as.area.end - (i + 1) * PGSIZE);
// //   if (i == USER_STACK_PAGES-1){
// //     ustack = pa;
// //     Log("ustack is %x", ustack);
// //   }
// // }
// //   uintptr_t sp = (uintptr_t)ustack + USER_STACK_SIZE;


//   void *ustack = new_page(USER_STACK_PAGES);
//   for (int i = 0; i < USER_STACK_PAGES; i++) {
//   void *pa = (void *)((uintptr_t)ustack + i * PGSIZE);
//   map(&pcb->as,
//       (void *)(pcb->as.area.end - (i + 1) * PGSIZE),
//       pa,
//       1);
//     //Log("vstack is %x", pcb->as.area.end - (i + 1) * PGSIZE);
//   // if (i == USER_STACK_PAGES-1){
//   //   ustack = pa;
//   // }
// }
//     // Log("ustack is %x", ustack);
//   uintptr_t sp = (uintptr_t)ustack + USER_STACK_SIZE;
//   uintptr_t vp_offset = (uintptr_t)ustack + USER_STACK_SIZE - (uintptr_t)pcb->as.area.end;
//   //vp_offset = 0;


//   //uintptr_t sp = (uintptr_t)pcb->as.area.end;

//   Area ustack_area = {
//     .start = ustack,
//     .end   = (void *)((uintptr_t)ustack + USER_STACK_SIZE)
//   };

//   //   Area ustack_area = {
//   //   .start = (void *)(pcb->as.area.end - USER_STACK_SIZE),
//   //   .end   = (void *)(pcb->as.area.end)
//   // };


//   pcb->cp = ucontext(&pcb->as, ustack_area, (void *)entry);


//   /* 4. 保证 argv[0] 非 NULL（exec 语义兜底） */

//   // 2. argv
//   int argc = 0;
//   while (argv && argv[argc]) argc++;
//   // if (argc == 0) {
//   //   static char *default_argv[1];
//   //   default_argv[0] = (char *)filename;
//   //   argv = default_argv;
//   //   argc = 1;
//   // }
//   if (argc <= 0)
//     Log("warning: argc is %d", argc);
//   //argc++;
//   // 1. envp
//   int envc = 0;
//   while (envp && envp[envc]) envc++;
//   int size = 0;
//   int sizeArgv = 0;
//   for (int i = 0; i < argc; i++){
//     sizeArgv += strlen(argv[i])+1;
//     size += (strlen(argv[i])+1)/4+1;
//   }
//     //Log("Start utext: %d", envc);
//   envc = 0;   //FOR PASSING THE TEST
//   // for (int i = 0; i < envc; i++){
//   //   size += (strlen(envp[i])+1)/4+1;
//   // }
//   //Log("Finish utext");
//   size += 2;
//   size += argc + envc + 10;

//   sp -= size * sizeof(uintptr_t);

//   uintptr_t argc_ptr = sp;
//   *((int *)argc_ptr) = argc;

//   uintptr_t *argv_ptrs = (uintptr_t *)sp + 1;
//   argv_ptrs[argc] = (uintptr_t)NULL;

//   uintptr_t *envp_ptrs = (uintptr_t *)sp + (1 + argc + 1);
//   envp_ptrs[envc] = (uintptr_t)NULL;

//   uintptr_t *argvArr = (uintptr_t *)envp_ptrs + (envc + 1);

//   uintptr_t *envpArr = (uintptr_t *)argvArr + (sizeArgv + 1); 

//   uintptr_t tmpPtr1 = (uintptr_t)argvArr;

//   // strcpy((char *)tmpPtr1, filename);
//   // argv_ptrs[0] = tmpPtr1 - vp_offset;
//   // tmpPtr1 += ((strlen(filename)+1)/4 + 1) * sizeof(uintptr_t);
//   // for (int i = 0; i < argc; i++){
//   //   strcpy((char *)tmpPtr1, argv[i]);
//   //   argv_ptrs[i] = tmpPtr1 - vp_offset;
//   //   tmpPtr1 += (strlen(argv[i])+1) * sizeof(uintptr_t);
//   // }
//   // uintptr_t tmpPtr2 = (uintptr_t)envpArr;
//   // for (int i = 0; i < envc; i++){
//   //   strcpy((char *)tmpPtr2, envp[i]);
//   //   envp_ptrs[i] = tmpPtr2 - vp_offset;
//   //   tmpPtr2 += (strlen(envp[i])+1)* sizeof(uintptr_t);
//   // }
//   for (int i = 0; i < argc; i++){
//     strcpy((char *)tmpPtr1, argv[i]);
//     argv_ptrs[i] = tmpPtr1 - vp_offset; // 存入用户虚拟地址
//     tmpPtr1 += ((strlen(argv[i])+1)/4+1) * sizeof(uintptr_t);    // 移除 * sizeof(uintptr_t)
//   }
//     uintptr_t tmpPtr2 = (uintptr_t)envpArr;
//   for (int i = 0; i < envc; i++){
//     strcpy((char *)tmpPtr2, envp[i]);
//     envp_ptrs[i] = tmpPtr2 - vp_offset;
//     tmpPtr2 += ((strlen(envp[i])+1)/4+1) * sizeof(uintptr_t);
//   }
//   sp -= sizeof(uintptr_t);

//   //Log("proc test: %s",    (char *)(*(char **)(argc_ptr+sizeof(uintptr_t)))    );


//   //char **argv2 = (char **)&((uintptr_t *)argc_ptr)[1];
//   //Log("proc test2: %s",  argv2[0]);
//   //Log("%x", argc_ptr);

//   //uintptr_t argc_addr = sp;

//   /* 10. 创建用户上下文 */

//   /* 11. 设置寄存器（物理地址） */
//   // uintptr_t offset_sp = sptop - sp;
//   // uintptr_t offset_argc = sptop - argc_ptr;
//   uintptr_t vaddr_sp = sp - vp_offset;
//   uintptr_t vaddr_argc = argc_ptr - vp_offset;

//   // vaddr_sp = sp;
//   // vaddr_argc = argc_ptr;

//   pcb->cp->gpr[2]  = vaddr_sp;        // sp
//   pcb->cp->gpr[10] = vaddr_argc; // a0 = &argc

//   Log("Sp is %x, offset is %x", vaddr_sp, vp_offset);
//   // Log("asaddrend is %x", pcb->as.area.end);

//   //printf("max brk is %x", pcb->max_brk);

//   return true;  

// }

void hello_fun(void *arg) {
  int j = 1;
  while (1) {
    j ++;
    if (j % 10 == 0){
      Log("Hello World from Nanos-lite with arg '%d' for the %dth time!", (uintptr_t)arg, j);
    }
    yield();
  }
}

void init_proc() {
  //PA3
  // switch_boot_pcb();
  // Log("Initializing processes...");
  // // load program here
  // //naive_uload(NULL, NULL);
  // naive_uload(current, "/bin/nterm");

  //PA4
  Log("Initializing processes...");
  //context_kload(&pcb[1], hello_fun, (void *)2);

  char *a = NULL;
  char *b = NULL;
  context_uload(&pcb[0], "/bin/nterm", &a, &b);



  context_uload(&pcb[1], "/bin/hello", &a, &b);


  context_uload(&pcb[2], "/bin/typing-game", &a, &b);
  //context_kload(&pcb[1], hello_fun, (void *)1);
  Log("procinit pdir:%x", (uintptr_t)(&pcb[0])->cp->pdir);

  switch_boot_pcb();
}

static int scheduleIdx = 0;
static int scheduleCount = 100;

Context* schedule(Context *prev) {
  //assert(!ienabled());
    if (current != NULL) {
    current->cp = prev;
  }

  //   AM_INPUT_KEYBRD_T ev = io_read(AM_INPUT_KEYBRD);
  // if (ev.keydown && ev.keycode == AM_KEY_F1) fg_pcb=0;
  // else if (ev.keydown && ev.keycode == AM_KEY_F2) fg_pcb=2;




  //Log("Enter Schedule");
  //简单轮询调度
  if (current == &pcb[fg_pcb]) {
    if (scheduleIdx < scheduleCount){
      scheduleIdx++;
    }
    else{
      current = &pcb[1];
      scheduleIdx = 0;
    }
    //Log("Change to 1");
  } else {
    current = &pcb[fg_pcb];
    //Log("Change to 0");
 }
  //assert(!ienabled());
  //Log("schedule pdir2:%x", (uintptr_t)(current)->cp->pdir);
  
  return current->cp;
}
