#include <stdint.h>
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>

int main(int argc, char *argv[], char *envp[]);
extern char **environ;
void call_main(uintptr_t *args) {
  // char *empty[] =  {NULL };
  // environ = empty;
  // exit(main(0, empty, empty));
  // assert(0);

  int argc = args[0];
  //printf("argc%d\n", argc);

  //char **argv = (char **)&args[1];
  char **argv = (char **)&((uintptr_t *)args)[1];
  
  //char **envp = argv + argc + 1;
  //WARNING SOMETHING MAYBE WRONG HERE

  //printf("Test: %s\n", argv[0]);
  static char *envp[] = {
    "PATH=/bin:/usr/bin",
    NULL
  };

  environ = envp;

  printf("Call Main:\n");
  for (int i = 0; i < argc; i++){
    printf("%s ", argv[i]);
  }
  printf("\n");
  //printf("main = %x\n", main);

  exit(main(argc, argv, envp));
  assert(0);
}
