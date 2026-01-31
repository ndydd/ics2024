#include <fs.h>

typedef size_t (*ReadFn) (void *buf, size_t offset, size_t len);
typedef size_t (*WriteFn) (const void *buf, size_t offset, size_t len);

typedef struct {
  char *name;
  size_t size;
  size_t disk_offset;
  ReadFn read;
  WriteFn write;
} Finfo;

size_t ramdisk_read(void *buf, size_t offset, size_t len);
size_t ramdisk_write(const void *buf, size_t offset, size_t len);
size_t serial_write(const void *buf, size_t offset, size_t len);
size_t events_read(void *buf, size_t offset, size_t len);
size_t dispinfo_read(void *buf, size_t offset, size_t len);
size_t fb_write(const void *buf, size_t offset, size_t len);

enum {FD_STDIN, FD_STDOUT, FD_STDERR, FD_FB};

size_t invalid_read(void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

size_t invalid_write(const void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

/* This is the information about all files in disk. */
static Finfo file_table[] __attribute__((used)) = {
  [FD_STDIN]  = {"stdin", 0, 0, invalid_read, invalid_write},
  [FD_STDOUT] = {"stdout", 0, 0, invalid_read, serial_write},
  [FD_STDERR] = {"stderr", 0, 0, invalid_read, serial_write},
    {"/dev/fb",     0, 0, invalid_read, fb_write},
    {"/dev/events", 0, 0, events_read, invalid_write},
    { "/proc/dispinfo", 0, 0, dispinfo_read, invalid_write },
    {"/dev/tty", 0, 0, invalid_read, serial_write},
#include "files.h"
};

static size_t open_offset[sizeof(file_table) / sizeof(file_table[0])];

int fs_open(const char *pathname, int flags, int mode) {
  for (int i = 0; i < sizeof(file_table) / sizeof(file_table[0]); i++) {
    if (strcmp(file_table[i].name, pathname) == 0) {
      open_offset[i] = 0;
      return i;
    }
  }



  // sfs 不允许打开不存在的文件
  //assert(0);
  return -1;
}

size_t fs_read(int fd, void *buf, size_t len) {
  Finfo *f = &file_table[fd];

  // stdin 直接忽略
  if (fd == FD_STDIN) {
    return 0;
  }

  size_t ret;
  if (f->read != NULL){
    ret = f->read(buf, f->disk_offset + open_offset[fd], len);
    open_offset[fd] += ret;
    return ret;
  }

  // 越界保护
  if (open_offset[fd] >= f->size) {
    return 0;
  }

  size_t remain = f->size - open_offset[fd];
  if (len > remain) {
    len = remain;
  }


  if (f->read == NULL){
    ret = ramdisk_read(buf, f->disk_offset + open_offset[fd], len);
  }

  open_offset[fd] += ret;
  
  //Log("fsread suceess");

  return ret;
}

int fs_close(int fd) {
  return 0;
}

size_t fs_write(int fd, const void *buf, size_t len) {
  Finfo *f = &file_table[fd];

  ////stdout / stderr：输出到串口
  // if (fd == FD_STDOUT || fd == FD_STDERR) {
  //   const char *p = buf;
  //   for (size_t i = 0; i < len; i++) {
  //     putch(p[i]);
  //   }
  //   return len;
  // }
  size_t ret;
  if (f->write){
    ret = f->write(
    buf,
    f->disk_offset + open_offset[fd],
    len
    );
    //Log("offset: %d", open_offset[fd]);
    open_offset[fd] += ret;

    return ret;
  }

  // stdin：直接忽略
  if (fd == FD_STDIN) {
    return 0;
  }

  // 越界保护
  if (open_offset[fd] >= f->size) {
    return 0;
  }

  size_t remain = f->size - open_offset[fd];
  if (len > remain) {
    len = remain;
  }

  
  if (f->write == NULL){
    ret = ramdisk_write(
    buf,
    f->disk_offset + open_offset[fd],
    len
    );
  }

  

  open_offset[fd] += ret;

  //Log("fswrite suceess");

  return ret;
}

size_t fs_lseek(int fd, size_t offset, int whence) {
  Finfo *f = &file_table[fd];
  size_t new_offset = 0;

  switch (whence) {
    case SEEK_SET:
      new_offset = offset;
      break;

    case SEEK_CUR:
      new_offset = open_offset[fd] + offset;
      break;

    case SEEK_END:
      new_offset = f->size + offset;
      break;

    default:
      assert(0);
  }

  // 越界截断
  if (new_offset > f->size && (f->write==NULL && f->read==NULL)) {
    new_offset = f->size;
  }

  open_offset[fd] = new_offset;

  //Log("fslseek suceess: %d", offset);

  return new_offset;
}


void init_fs() {
  // TODO: initialize the size of /dev/fb
  AM_GPU_CONFIG_T cfg;
  ioe_read(AM_GPU_CONFIG, &cfg);

  // framebuffer = width * height * 4 bytes
  file_table[FD_FB].size = cfg.width * cfg.height * 4;
}
