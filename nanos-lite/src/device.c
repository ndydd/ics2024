#include <common.h>

#if defined(MULTIPROGRAM) && !defined(TIME_SHARING)
# define MULTIPROGRAM_YIELD() yield()
#else
# define MULTIPROGRAM_YIELD()
#endif

#define NAME(key) \
  [AM_KEY_##key] = #key,

static const char *keyname[256] __attribute__((used)) = {
  [AM_KEY_NONE] = "NONE",
  AM_KEYS(NAME)
};

static int screen_w = 0;
static int screen_h = 0;

size_t serial_write(const void *buf, size_t offset, size_t len) {
  //yield();
  const char *p = buf;
  for (size_t i = 0; i < len; i++) {
    putch(p[i]);   // 或 putchar
  }
  return len;


}

size_t events_read(void *buf, size_t offset, size_t len) {
  //yield();
  AM_INPUT_KEYBRD_T ev;
  ioe_read(AM_INPUT_KEYBRD, &ev);

  // 没有有效事件
  if (ev.keycode == AM_KEY_NONE) {
    return 0;
  }

  // 事件字符串缓冲
  char *p = (char *)buf;

  // kd / ku
  const char *type = ev.keydown ? "kd" : "ku";
  const char *name = keyname[ev.keycode];

  // 格式化输出
  int n = snprintf(p, len, "%s %s\n", type, name);
  //Log("%s %s\n", type, name);

  // snprintf 返回的是“理论长度”，要防止超过 len
  if (n < 0) return 0;
  if ((size_t)n > len) return len;

  return n;
}

size_t dispinfo_read(void *buf, size_t offset, size_t len) {
  AM_GPU_CONFIG_T cfg = io_read(AM_GPU_CONFIG);

  char info[64];
  int info_len = snprintf(info, sizeof(info),
                          "WIDTH:%d\nHEIGHT:%d\n",
                          cfg.width, cfg.height);

  // 最多拷贝 len 字节
  if (info_len > len) {
    info_len = len;
  }

  memcpy(buf, info, info_len);
  return info_len;
}

size_t fb_write(const void *buf, size_t offset, size_t len) {
  //yield();


if (len == 0) return 0;

  size_t pixel_offset = offset / 4;
  size_t pixels = len / 4;

  int x = pixel_offset % screen_w;
  int y = pixel_offset / screen_w;

  uint32_t *p = (uint32_t *)buf;
  // for (int i = 0; i < 30; i++){
  //   Log("%x", p[i]);
  // }
  // uint32_t a[128];
  // memset(a, 0xffffff, sizeof(uint32_t));
  // for (y = 0; y < 128; y++){
  //     AM_GPU_FBDRAW_T ev = {
  //     .x = x,
  //     .y = y,
  //     .w = draw_pixels,
  //     .h = 1,
  //     .pixels = a,
  //     .sync = false,   // 关键：立即刷新
  //   };

  //   ioe_write(AM_GPU_FBDRAW, &ev);
  // }
  while (pixels > 0) {
    // 当前行还能画多少像素
    
    int line_remain = screen_w - x;
    int draw_pixels = pixels < line_remain ? pixels : line_remain;
    AM_GPU_FBDRAW_T ev = {
      .x = x,
      .y = y,
      .w = draw_pixels,
      .h = 1,
      .pixels = p,
      .sync = false,   // 关键：立即刷新
    };

    ioe_write(AM_GPU_FBDRAW, &ev);

    pixels -= draw_pixels;
    p += draw_pixels;

    // 下一行从 x = 0 开始
    x = 0;
    y++;
  }

  AM_GPU_FBDRAW_T ev = {
      .x = 0,
      .y = 0,
      .w = 0,
      .h = 0,
      .pixels = 0,
      .sync = true,   // 关键：立即刷新
    };

  ioe_write(AM_GPU_FBDRAW, &ev);

  return len;
}

void init_device() {
  Log("Initializing devices...");
  ioe_init();
  AM_GPU_CONFIG_T cfg;
  ioe_read(AM_GPU_CONFIG, &cfg);
  screen_w = cfg.width;
  screen_h = cfg.height;
}
