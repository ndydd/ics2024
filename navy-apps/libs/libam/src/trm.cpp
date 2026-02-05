#include <am.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>

Area heap;

void putch(char ch) {
    write(1, &ch, 1);
}

void halt(int code) {
    // 在 Navy 中，程序的终止应该调用 exit 系统调用
  // 这会向操作系统返回状态码并回收资源
  exit(code);
  
  // 这里的死循环是为了符合 AM 的规范：halt 之后不应返回
  while (1);
}
