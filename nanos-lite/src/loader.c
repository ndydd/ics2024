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

uintptr_t maxva = 0;

    Elf_Ehdr ehdr;

  // 1. 打开 ELF 文件
  int fd = fs_open(filename, 0, 0);


  if (fd < 0){
    Log("File Open failed, Name:%s", filename);
    //assert(fd >= 0);
    return 0;
  }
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
      // // 5.1 加载文件内容到虚拟地址
      // fs_lseek(fd, phdr.p_offset, SEEK_SET);
      // fs_read(fd, (void *)phdr.p_vaddr, phdr.p_filesz);

      // // 5.2 清零 BSS 段
      // if (phdr.p_memsz > phdr.p_filesz) {
      //   memset(
      //     (void *)(phdr.p_vaddr + phdr.p_filesz),
      //     0,
      //     phdr.p_memsz - phdr.p_filesz
      //   );
      // }


      //From Chatgpt
      // uintptr_t seg_end = phdr.p_vaddr + phdr.p_memsz;
      // if (seg_end > maxva) {
      //   maxva = seg_end;
      // }

      // uintptr_t va_start = phdr.p_vaddr;
      // uintptr_t va_end   = phdr.p_vaddr + phdr.p_memsz;

      // uintptr_t file_off = phdr.p_offset;
      // uintptr_t file_sz  = phdr.p_filesz;
      // Log("Vastart: %x, Vaend: %x", va_start, va_end);
      // //Log("ELF seg vaddr=%x memsz=%x", phdr.p_vaddr, phdr.p_memsz);

      // for (uintptr_t va = va_start; va < va_end; va += PGSIZE) {

      //   // 1. 分配一页物理内存
      //   void *pa = new_page(1);

      //   // 2. 建立映射：va → pa
      //   map(&pcb->as,
      //       (void *)va,
      //       pa,
      //       1);

      //   // 3. 从文件拷贝内容（只拷贝 filesz 覆盖的部分）
      //   uintptr_t page_off = va - va_start;
      //   uintptr_t copy_sz  = 0;

      //   if (page_off < file_sz) {
      //     copy_sz = file_sz - page_off;
      //     if (copy_sz > PGSIZE)
      //       copy_sz = PGSIZE;

      //     fs_lseek(fd, file_off + page_off, SEEK_SET);
      //     fs_read(fd, pa, copy_sz);
      //   }

      //   // 4. 清零 BSS（页内剩余部分）
      //   if (copy_sz < PGSIZE) {
      //     memset((char *)pa + copy_sz, 0, PGSIZE - copy_sz);
      //   }

      // 1. 计算对齐后的边界
      uintptr_t vaddr_start = phdr.p_vaddr;
      uintptr_t vaddr_end   = phdr.p_vaddr + phdr.p_memsz;
      
      uintptr_t va_start_page = ROUNDDOWN(vaddr_start, PGSIZE);
      uintptr_t va_end_page   = ROUNDUP(vaddr_end, PGSIZE);
      
      // 2. 计算总页数并一次性分配
      size_t pg_count = (va_end_page - va_start_page) / PGSIZE;
      void *pa_base = new_page(pg_count); 

      // 更新 maxva
      if (vaddr_end > maxva) maxva = vaddr_end;

      // 3. 循环映射并拷贝内容
      for (size_t i = 0; i < pg_count; i++) {
        uintptr_t cur_va = va_start_page + i * PGSIZE;
        void *cur_pa = (uint8_t *)pa_base + i * PGSIZE;

        // 建立映射
        map(&pcb->as, (void *)cur_va, cur_pa, 1);

        // 初始化：先清零该物理页（处理 BSS 部分）
        memset(cur_pa, 0, PGSIZE);

        // 确定当前页与文件数据的交集范围
        // 文件数据在虚拟地址空间的区间是 [vaddr_start, vaddr_start + p_filesz)
        uintptr_t file_data_end = vaddr_start + phdr.p_filesz;
        uintptr_t intersect_start = (cur_va >= vaddr_start) ? cur_va : vaddr_start;
        uintptr_t intersect_end   = (cur_va + PGSIZE <= file_data_end) ? cur_va + PGSIZE : file_data_end;

        if (intersect_start < intersect_end) {
          uintptr_t copy_sz = intersect_end - intersect_start;
          uintptr_t offset_in_page = intersect_start - cur_va;
          uintptr_t offset_in_file = phdr.p_offset + (intersect_start - vaddr_start);

          fs_lseek(fd, offset_in_file, SEEK_SET);
          fs_read(fd, (uint8_t *)cur_pa + offset_in_page, copy_sz);
        }
      }
    }
  }
  
  pcb->max_brk = ROUNDUP(maxva, PGSIZE);
  // Log("Max mmbrk is %x", pcb->max_brk);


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

