#include <am.h>
#include <nemu.h>
#include <klib.h>

#define SYNC_ADDR (VGACTL_ADDR + 4)

void __am_gpu_init() {
  // int i;
  // uint32_t ctrl = inl(VGACTL_ADDR);   // vgactl_port_base[0]
  // int w = ctrl >> 16;                  // 高 16 位为宽
  // int h = ctrl & 0xffff;               // 低 16 位为高
  // uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;
  // for (i = 0; i < w * h; i ++) fb[i] = 0xFFFF;
  // outl(SYNC_ADDR, 1);
}

void __am_gpu_config(AM_GPU_CONFIG_T *cfg) {
  uint32_t ctrl = inl(VGACTL_ADDR);   // vgactl_port_base[0]
  int w = ctrl >> 16;                  // 高 16 位为宽
  int h = ctrl & 0xffff;               // 低 16 位为高
  *cfg = (AM_GPU_CONFIG_T) {
    .present = true, .has_accel = false,
    .width = w, .height = h,
    .vmemsz = w*h*sizeof(uint32_t)
  };
}

// void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl) {
//   if (ctl->sync) {
//     outl(SYNC_ADDR, 1);
//   }
// }


void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl) {
  if (ctl->sync) {
      outl(SYNC_ADDR, 1);
    return;
  }

  

  uint32_t ctrl = inl(VGACTL_ADDR);
  int screen_w = (int)(ctrl >> 16);
  //int screen_h = (int)(ctrl & 0xffff);


  uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;


  uint32_t *src = (uint32_t *)(uintptr_t)ctl->pixels;
  // if (!ctl->pixels)
  //   printf("pixels is null\n");



  int dx = ctl->x;
  int dy = ctl->y;

  int copy_w = ctl->w;
  int copy_h = ctl->h;

  int i, j;

  for (i = 0; i < copy_h; i++){
    for (j = 0; j < copy_w; j++){
      fb[(i+ dy) * screen_w + (j + dx)] = src[i*copy_w + j]; //src[i*copy_w + j];
      //(i+ dy) * screen_w + (j + dx)
    }
  }

  // for (i = 0; i < screen_w * screen_h/32/32; i ++) fb[i] = 0xFFFFFF; 

  //int i;
  //uint32_t ctrl = inl(VGACTL_ADDR);   // vgactl_port_base[0]
  // int w = ctrl >> 16;                  // 高 16 位为宽
  // int h = ctrl & 0xffff;               // 低 16 位为高
  //uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;
  //for (i = 0; i < 100; i ++) fb[i] = i;
  //outl(SYNC_ADDR, 1);

}

void __am_gpu_status(AM_GPU_STATUS_T *status) {
  status->ready = true;
}
