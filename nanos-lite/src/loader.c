#include <proc.h>
#include <elf.h>
#include <fs.h>        // fs_open / fs_read / fs_lseek


#ifdef __LP64__
# define Elf_Ehdr Elf64_Ehdr
# define Elf_Phdr Elf64_Phdr
#else
# define Elf_Ehdr Elf32_Ehdr
# define Elf_Phdr Elf32_Phdr
#endif

size_t ramdisk_read(void *buf, size_t offset, size_t len);

uintptr_t loader(PCB *pcb, const char *filename) {
  // Elf_Ehdr ehdr;

  // // 1. 读取 ELF Header（从 ramdisk 起始位置）
  // ramdisk_read(&ehdr, 0, sizeof(Elf_Ehdr));

  // // 2. 校验 ELF magic（强烈建议）
  // assert(ehdr.e_ident[0] == 0x7f);
  // assert(ehdr.e_ident[1] == 'E');
  // assert(ehdr.e_ident[2] == 'L');
  // assert(ehdr.e_ident[3] == 'F');

  // // 3. 读取 Program Header Table
  // Elf_Phdr phdr;
  // for (int i = 0; i < ehdr.e_phnum; i++) {
  //   ramdisk_read(
  //     &phdr,
  //     ehdr.e_phoff + i * sizeof(Elf_Phdr),
  //     sizeof(Elf_Phdr)
  //   );

  //   // 4. 只加载 PT_LOAD 段
  //   if (phdr.p_type == PT_LOAD) {
  //     // 4.1 把文件中的内容加载到内存
  //     ramdisk_read(
  //       (void *)phdr.p_vaddr,
  //       phdr.p_offset,
  //       phdr.p_filesz
  //     );

  //     // 4.2 清零 .bss（memsz > filesz）
  //     if (phdr.p_memsz > phdr.p_filesz) {
  //       memset(
  //         (void *)(phdr.p_vaddr + phdr.p_filesz),
  //         0,
  //         phdr.p_memsz - phdr.p_filesz
  //       );
  //     }
  //   }
  // }

  // // 5. 返回程序入口地址
  // return ehdr.e_entry;



    Elf_Ehdr ehdr;

  // 1. 打开 ELF 文件
  int fd = fs_open(filename, 0, 0);



  assert(fd >= 0);
  // 2. 读取 ELF Header
  fs_read(fd, &ehdr, sizeof(Elf_Ehdr));

  // 3. 校验 ELF magic
  assert(ehdr.e_ident[0] == 0x7f);
  assert(ehdr.e_ident[1] == 'E');
  assert(ehdr.e_ident[2] == 'L');
  assert(ehdr.e_ident[3] == 'F');

  // 4. 读取 Program Header Table
  for (int i = 0; i < ehdr.e_phnum; i++) {
    Elf_Phdr phdr;

    fs_lseek(fd,
      ehdr.e_phoff + i * sizeof(Elf_Phdr),
      SEEK_SET
    );

    fs_read(fd, &phdr, sizeof(Elf_Phdr));

    // 5. 只加载 PT_LOAD 段
    if (phdr.p_type == PT_LOAD) {
      // 5.1 加载文件内容到虚拟地址
      fs_lseek(fd, phdr.p_offset, SEEK_SET);
      fs_read(fd, (void *)phdr.p_vaddr, phdr.p_filesz);

      // 5.2 清零 BSS 段
      if (phdr.p_memsz > phdr.p_filesz) {
        memset(
          (void *)(phdr.p_vaddr + phdr.p_filesz),
          0,
          phdr.p_memsz - phdr.p_filesz
        );
      }
    }
  }

  // 6. 关闭文件
  fs_close(fd);

  // 7. 返回程序入口
  return ehdr.e_entry;
}

void naive_uload(PCB *pcb, const char *filename) {
  uintptr_t entry = loader(pcb, filename);
  Log("Jump to entry = %x", entry);
  ((void(*)())entry) ();
}

