#define SDL_malloc  malloc
#define SDL_free    free
#define SDL_realloc realloc

#define SDL_STBIMAGE_IMPLEMENTATION
#include "SDL_stbimage.h"

SDL_Surface* IMG_Load_RW(SDL_RWops *src, int freesrc) {
  assert(src->type == RW_TYPE_MEM);
  assert(freesrc == 0);
  // 直接利用 stb_image 从内存读取
  return NULL;
}

SDL_Surface* IMG_Load(const char *filename) {
FILE *fp = fopen(filename, "rb");
  if (!fp) return NULL;

  // 1. 获取文件大小
  fseek(fp, 0, SEEK_END);
  long size = ftell(fp);
  fseek(fp, 0, SEEK_SET);

  // 2. 读取文件内容到缓冲区
  char *buf = (char *)malloc(size);
  fread(buf, 1, size, fp);
  fclose(fp);

  // 3. 借助 stb_image 解码
  // 注意：STBIMG_LoadFromMemory 内部会创建 SDL_Surface
  SDL_Surface *s = STBIMG_LoadFromMemory(buf, size);

  // 4. 释放临时缓冲区
  free(buf);

  return s;
}

int IMG_isPNG(SDL_RWops *src) {
  return 0;
}

SDL_Surface* IMG_LoadJPG_RW(SDL_RWops *src) {
  return IMG_Load_RW(src, 0);
}

char *IMG_GetError() {
  return "Navy does not support IMG_GetError()";
}
