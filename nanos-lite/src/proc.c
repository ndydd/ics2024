#include <proc.h>

#define MAX_NR_PROC 4

void *pf = NULL;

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


#define USER_STACK_SIZE   (32 * 1024)
#define USER_STACK_PAGES  (USER_STACK_SIZE / PGSIZE)

void context_uload(PCB *pcb, const char *filename,
                   char *const argv[], char *const envp[]) {

  // uintptr_t entry = loader(pcb, filename);

  // pcb->cp = ucontext(
  //   &pcb->as,
  //   (Area){ .start = pcb->stack,
  //           .end   = pcb->stack + STACK_SIZE },
  //   (void *)entry
  // );

  // // -------- 构造用户栈参数 --------
  // uintptr_t sp = (uintptr_t)heap.end;

  // // 1. envp
  // int envc = 0;
  // while (envp && envp[envc]) envc++;

  // uintptr_t *envp_ptrs = (uintptr_t *)(sp -= (envc + 1) * sizeof(uintptr_t));
  // for (int i = 0; i < envc; i++) {
  //   envp_ptrs[i] = (uintptr_t)envp[i];
  // }
  // envp_ptrs[envc] = 0;

  // // 2. argv
  // int argc = 0;
  // while (argv && argv[argc]) argc++;

  // uintptr_t *argv_ptrs = (uintptr_t *)(sp -= (argc + 1) * sizeof(uintptr_t));
  // for (int i = 0; i < argc; i++) {
  //   argv_ptrs[i] = (uintptr_t)argv[i];
  // }
  // argv_ptrs[argc] = 0;

  // // 3. argc
  // uintptr_t *argc_ptr = (uintptr_t *)(sp -= sizeof(uintptr_t));
  // *argc_ptr = argc;

  // // 把 argc 地址交给用户态
  // pcb->cp->gpr[10] = (uintptr_t)argc_ptr;

  // pcb->max_brk = (uintptr_t)heap.start;

  /* 1. 加载 ELF（直接加载到物理内存） */
  uintptr_t entry = loader(pcb, filename);

  /* 2. 分配用户栈（物理地址，32KB） */
  void *ustack = new_page(USER_STACK_PAGES);
  uintptr_t sp = (uintptr_t)ustack + USER_STACK_SIZE;


  Area ustack_area = {
    .start = ustack,
    .end   = (void *)((uintptr_t)ustack + USER_STACK_SIZE)
  };
  

  pcb->cp = ucontext(NULL, ustack_area, (void *)entry);

  /* 4. 保证 argv[0] 非 NULL（exec 语义兜底） */

  // 2. argv
  int argc = 0;
  while (argv && argv[argc]) argc++;
  if (argc == 0) {
    static char *default_argv[1];
    default_argv[0] = (char *)filename;
    argv = default_argv;
    argc = 1;
  }
  // 1. envp
  int envc = 0;
  while (envp && envp[envc]) envc++;
  int size = 0;
  int sizeArgv = 0;
  for (int i = 0; i < argc; i++){
    size += strlen(argv[i])+1;
  }
  sizeArgv = size;
  for (int i = 0; i < envc; i++){
    size += strlen(envp[i])+1;
  }
  size += 2;
  size += argc + envc + 10;

  sp -= size * sizeof(uintptr_t);
  uintptr_t argc_ptr = sp;
  *((int *)argc_ptr) = argc;

  uintptr_t *argv_ptrs = (uintptr_t *)(sp + 1 * sizeof(uintptr_t));
  argv_ptrs[argc] = (uintptr_t)NULL;

  uintptr_t *envp_ptrs = (uintptr_t *)(sp + (1 + argc + 1)  * sizeof(uintptr_t));
  envp_ptrs[envc] = (uintptr_t)NULL;

  uintptr_t *argvArr = (uintptr_t *)(envp_ptrs + (envc + 1) * sizeof(uintptr_t));

  uintptr_t *envpArr = (uintptr_t *)(argvArr + (sizeArgv + 1) * sizeof(uintptr_t)); 

  uintptr_t tmpPtr1 = (uintptr_t)argvArr;
  for (int i = 0; i < argc; i++){
    strcpy((char *)tmpPtr1, argv[i]);
    argv_ptrs[i] = tmpPtr1;
    tmpPtr1 += (strlen(argv[i])+1) * sizeof(uintptr_t);
  }
  uintptr_t tmpPtr2 = (uintptr_t)envpArr;
  for (int i = 0; i < envc; i++){
    strcpy((char *)tmpPtr2, envp[i]);
    envp_ptrs[i] = tmpPtr2;
    tmpPtr2 += (strlen(envp[i])+1)* sizeof(uintptr_t);
  }
  sp -= sizeof(uintptr_t);

  //Log("proc test: %s",    (char *)(*(char **)(argc_ptr+sizeof(uintptr_t)))    );


  //char **argv2 = (char **)&((uintptr_t *)argc_ptr)[1];
  //Log("proc test2: %s",  argv2[0]);
  //Log("%x", argc_ptr);

  //uintptr_t argc_addr = sp;

  /* 10. 创建用户上下文 */

  /* 11. 设置寄存器（物理地址） */
  pcb->cp->gpr[2]  = sp;        // sp
  pcb->cp->gpr[10] = argc_ptr; // a0 = &argc

}

void hello_fun(void *arg) {
  int j = 1;
  while (1) {
    j ++;
    if (j % 50000 == 0){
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
  context_kload(&pcb[0], hello_fun, (void *)1);
  //context_kload(&pcb[1], hello_fun, (void *)2);

  char *a = NULL;
  char *b = NULL;
  context_uload(&pcb[1], "/bin/nterm", &a, &b);


  switch_boot_pcb();

}

Context* schedule(Context *prev) {
  //Log("Enter Schedule");
    if (current != NULL) {
    current->cp = prev;
  }

  // 简单轮询调度
  if (current == &pcb[0]) {
    current = &pcb[1];
  } else {
    current = &pcb[0];
  }

  return current->cp;
}
