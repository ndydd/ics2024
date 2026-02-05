#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int evtdev = -1;
static int fbdev = -1;
static int screen_w = 0, screen_h = 0;
static int canvas_w, canvas_h;
static int canvas_x, canvas_y;

uint32_t NDL_GetTicks() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  uint32_t t = tv.tv_sec*1000000+tv.tv_usec;
  t /= 1000;
  return (uint32_t)t;
}

int NDL_PollEvent(char *buf, int len) {
  static int fd = -1;

  if (fd < 0) {
    fd = open("/dev/events", 0);
    if (fd < 0) return 0;
  }

  return read(fd, buf, len);
}

static void query_screen_size() {
  int fd = open("/proc/dispinfo", 0, 0);
  //assert(fd >= 0);

  char buf[64];
  int n = read(fd, buf, sizeof(buf) - 1);
  //assert(n > 0);
  buf[n] = '\0';

  close(fd);

  // 解析 WIDTH / HEIGHT
  sscanf(buf, "WIDTH:%d\nHEIGHT:%d\n", &screen_w, &screen_h);
}


void NDL_OpenCanvas(int *w, int *h) {
    
  query_screen_size();
  if (w && h && *w > 0 && *h > 0) {
    // 画布不能超过屏幕
    if (*w > screen_w) *w = screen_w;
    if (*h > screen_h) *h = screen_h;
  } else {
    // 默认全屏
    if (w) *w = screen_w;
    if (h) *h = screen_h;
  }

  canvas_w = w ? *w : screen_w;
  canvas_h = h ? *h : screen_h;
 canvas_x = (screen_w - canvas_w) / 2;
 canvas_y = (screen_h - canvas_h) / 2;

  
  if (getenv("NWM_APP")) {
    int fbctl = 4;
    fbdev = 5;
    screen_w = *w; screen_h = *h;
    char buf[64];
    int len = sprintf(buf, "%d %d", screen_w, screen_h);
    // let NWM resize the window and create the frame buffer
    write(fbctl, buf, len);
    while (1) {
      // 3 = evtdev
      int nread = read(3, buf, sizeof(buf) - 1);
      if (nread <= 0) continue;
      buf[nread] = '\0';
      if (strcmp(buf, "mmap ok") == 0) break;
    }
    close(fbctl);
  }
}

void NDL_DrawRect(uint32_t *pixels, int x, int y, int w, int h) {
  int fb = open("/dev/fb", 0);
  if (fb < 0) return;

  for (int i = 0; i < h; i++) {
    // 计算 framebuffer 中的字节偏移
    size_t offset = ((y + i) * screen_w + x) * 4;

    // 移动文件指针
    lseek(fb, offset, SEEK_SET);

    // 写一行像素
    write(fb, pixels + i * w, w * 4);
  }

  close(fb);
}

void NDL_OpenAudio(int freq, int channels, int samples) {
}

void NDL_CloseAudio() {
}

int NDL_PlayAudio(void *buf, int len) {
  return 0;
}

int NDL_QueryAudio() {
  return 0;
}

int NDL_Init(uint32_t flags) {
  if (getenv("NWM_APP")) {
    evtdev = 3;
  }
  return 0;
}

void NDL_Quit() {
}
