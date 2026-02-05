#include <NDL.h>
#include <SDL.h>
#include <assert.h>
#include <string.h>

#define keyname(k) #k,

static const char *keyname[] = {
  "NONE",
  _KEYS(keyname)
};

int SDL_PushEvent(SDL_Event *ev) {
  return 0;
}

int SDL_PollEvent(SDL_Event *ev) {
if (ev == NULL) return 0;

  char buf[64];
  // NDL_PollEvent 成功读取返回 1，否则返回 0
  if (NDL_PollEvent(buf, sizeof(buf))) {
    
    // 1. 判断事件类型
    if (strncmp(buf, "kd", 2) == 0) {
      ev->type = SDL_KEYDOWN;
    } else if (strncmp(buf, "ku", 2) == 0) {
      ev->type = SDL_KEYUP;
    } else {
      return 0; // 暂时不处理鼠标等其他事件
    }

    // 2. 解析按键名并转换
    // buf 的格式通常是 "kd KEY_NAME\n"
    char key_name[32];
    sscanf(buf + 3, "%s", key_name); // 过滤掉末尾的换行符

    // 3. 将字符串映射为 SDL 的按键常量 (SDLK_XXX)
    ev->key.keysym.sym = 0; // 初始化
    
    // 遍历按键映射表
    extern const char* keyname[]; // 这个数组通常在 event.c 顶部或头文件定义
    for (int i = 0; i < 83; i++) { // 83 是常见的按键总数，具体看你的实现
      if (keyname[i] && strcmp(key_name, keyname[i]) == 0) {
        ev->key.keysym.sym = i;
        break;
      }
    }

    return 1;
  }

  return 0;
}

int SDL_WaitEvent(SDL_Event *event) {
  assert(event);

  char buf[64];

  while (1) {
    if (NDL_PollEvent(buf, sizeof(buf))) {

      // buf format: "kd KEY" or "ku KEY"
      char type[3];
      char key[32];

      sscanf(buf, "%2s %31s", type, key);

      // 查找 keycode
      int keycode = SDLK_NONE;
      for (int i = 0; i < sizeof(keyname) / sizeof(keyname[0]); i++) {
        if (strcmp(key, keyname[i]) == 0) {
          keycode = i;
          break;
        }
      }

      if (strcmp(type, "kd") == 0) {
        event->type = SDL_KEYDOWN;
        event->key.type = SDL_KEYDOWN;
        event->key.keysym.sym = keycode;
        return 1;
      }

      if (strcmp(type, "ku") == 0) {
        event->type = SDL_KEYUP;
        event->key.type = SDL_KEYUP;
        event->key.keysym.sym = keycode;
        return 1;
      }
    }
  }
}

int SDL_PeepEvents(SDL_Event *ev, int numevents, int action, uint32_t mask) {
  return 0;
}

uint8_t* SDL_GetKeyState(int *numkeys) {
  return NULL;
}
