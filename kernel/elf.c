#include "elf.h"
#include "pmm.h"
#include "paging.h"

uint32_t elf_load(vfs_node_t* node) {
    if (node == 0 || node->length < sizeof(Elf32_Ehdr)) {
        return 0;
    }

    Elf32_Ehdr ehdr;
    if (vfs_read(node, 0, sizeof(Elf32_Ehdr), (uint8_t*)&ehdr) != sizeof(Elf32_Ehdr)) {
        return 0;
    }

    /* Verify ELF magic bytes */
    if (ehdr.e_ident[0] != ELF_MAGIC0 ||
        ehdr.e_ident[1] != ELF_MAGIC1 ||
        ehdr.e_ident[2] != ELF_MAGIC2 ||
        ehdr.e_ident[3] != ELF_MAGIC3) {
        return 0;
    }

    for (uint16_t i = 0; i < ehdr.e_phnum; i++) {
        Elf32_Phdr phdr;
        uint32_t ph_off = ehdr.e_phoff + (uint32_t)i * ehdr.e_phentsize;
        if (vfs_read(node, ph_off, sizeof(Elf32_Phdr), (uint8_t*)&phdr) != sizeof(Elf32_Phdr)) {
            return 0;
        }

        if (phdr.p_type != PT_LOAD || phdr.p_memsz == 0) {
            continue;
        }

        /* Map 4 KB pages with USER permissions covering [p_vaddr, p_vaddr + p_memsz) */
        uint32_t page_start = phdr.p_vaddr & ~0xFFFU;
        uint32_t page_end   = (phdr.p_vaddr + phdr.p_memsz + PAGE_SIZE - 1) & ~0xFFFU;

        for (uint32_t addr = page_start; addr < page_end; addr += PAGE_SIZE) {
            uint32_t frame = pmm_alloc_frame();
            if (frame == 0) {
                return 0;
            }
            map_page(addr, frame, PAGE_PRESENT | PAGE_RW | PAGE_USER);
        }

        /* Zero entire segment first (handles .bss automatically) */
        uint8_t* dst = (uint8_t*)phdr.p_vaddr;
        for (uint32_t j = 0; j < phdr.p_memsz; j++) {
            dst[j] = 0;
        }

        /* Copy segment bytes from file */
        if (phdr.p_filesz > 0) {
            vfs_read(node, phdr.p_offset, phdr.p_filesz, dst);
        }
    }

    return ehdr.e_entry;
}
