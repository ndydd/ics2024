#include <am.h>
#include <nemu.h>

#define KEYDOWN_MASK 0x8000



void __am_input_keybrd(AM_INPUT_KEYBRD_T *kbd) {
  kbd->keydown = 0;
  kbd->keycode = AM_KEY_NONE;

  // 假设从串口或其他 IO 读取键值
  // 在 NEMU 中，通常通过 MMIO 读取 KBD_ADDR
  uint32_t key = *(volatile uint32_t *)(KBD_ADDR);

  if (key != 0) {          // 有按键事件
    kbd->keydown = (key & KEYDOWN_MASK) ? 1 : 0;
    kbd->keycode = key & ~KEYDOWN_MASK;

  } 
}

// 测试/手动触发函数


