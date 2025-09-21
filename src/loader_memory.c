#include "../include/loader_memory.h"
#include "../include/elf_dynamic.h"

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/mman.h>

#define MY_PAGE_SIZE 0x1000 // Using 4096 as fixed page size
#define PT_LOAD 1

void *map_segments(int fd, Elf64_Custom_Ehdr *ehdr, Elf64_Custom_Phdr **phdr, int *size)
{
    // Get total size to reserve
    size_t total_size = find_pt_load_segments(fd, ehdr, phdr, size);
    total_size = (total_size + MY_PAGE_SIZE - 1) & ~(MY_PAGE_SIZE - 1); // round up to page size
    printf("Total size to reserve: %lu\n", total_size);
    void *base_addr = mmap(NULL, total_size, PROT_NONE,
                           MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); //-1 because there is no file now
    if (base_addr == MAP_FAILED)
    { // 0 for offset
        perror("[ERROR] mmap failed to reserve memory");
        return NULL;
    }

    for (int i = 0; i < *size; i++)
    {
        if ((*phdr)[i].p_type != PT_LOAD)
            continue;

        off_t aligned_offset = (*phdr)[i].p_offset & ~(MY_PAGE_SIZE - 1);
        size_t offset_diff = (*phdr)[i].p_offset - aligned_offset;

        void *seg_addr = (uint8_t *)base_addr + (*phdr)[i].p_vaddr - offset_diff;
        size_t map_size = (*phdr)[i].p_memsz + offset_diff;
        map_size = (map_size + MY_PAGE_SIZE - 1) & ~(MY_PAGE_SIZE - 1);

        void *mapped = mmap((void *)seg_addr, map_size, PROT_READ | PROT_WRITE,
                            MAP_PRIVATE | MAP_FIXED, fd, aligned_offset);

        if (mapped == MAP_FAILED)
        {
            perror("[ERROR] mmap segment failed");
            printf("Details: vaddr=0x%lx offset=%lu map_size=%lu\n",
                   (*phdr)[i].p_vaddr, (*phdr)[i].p_offset, map_size);
            close(fd);
            munmap(base_addr, total_size);
            return NULL;
        }

        printf("Mapped segment at %p (vaddr: 0x%lx, memsz: %lu)\n",
               mapped, (*phdr)[i].p_vaddr, (*phdr)[i].p_memsz);
    }

    for (int i = 0; i < *size; i++)
    {
        if ((*phdr)[i].p_type != PT_LOAD)
            continue;

        off_t aligned_offset = (*phdr)[i].p_offset & ~(MY_PAGE_SIZE - 1);
        size_t offset_diff = (*phdr)[i].p_offset - aligned_offset;
        void *seg_addr = (uint8_t *)base_addr + (*phdr)[i].p_vaddr - offset_diff;
        size_t memsz_aligned = (*phdr)[i].p_memsz + offset_diff;
        memsz_aligned = (memsz_aligned + MY_PAGE_SIZE - 1) & ~(MY_PAGE_SIZE - 1);

        int prot = 0;
        if ((*phdr)[i].p_flags & 0x1)
            prot |= PROT_EXEC;
        if ((*phdr)[i].p_flags & 0x2)
            prot |= PROT_WRITE;
        if ((*phdr)[i].p_flags & 0x4)
            prot |= PROT_READ;

        if (mprotect(seg_addr, memsz_aligned, prot) < 0)
        {
            perror("[ERROR] mprotect failed");
            close(fd);
            munmap(base_addr, total_size);
            return NULL;
        }
    
        printf("Set protection: %s%s%s\n",
               ((*phdr)[i].p_flags & 0x1) ? "EXEC" : "",
               ((*phdr)[i].p_flags & 0x2) ? "WRITE" : "",
               ((*phdr)[i].p_flags & 0x4) ? "READ" : "");
        
        printf("to segment at %p (size: %lu)\n",
               seg_addr, memsz_aligned);
    }

    close(fd);
    return base_addr;
}

void apply_relocations(void *base_addr, Elf64_Custom_Phdr phdr[], int size)
{
    // Locate PT_DYNAMIC segment
    Elf64_Custom_Dyn *dyn_addr = 0;
    Elf64_Xword dyn_entries_number = 0;

    for (int i = 0; i < size; i++)
    {
        if (phdr[i].p_type == PT_DYNAMIC)
        {
            dyn_addr = (Elf64_Custom_Dyn *)((uintptr_t)base_addr + phdr[i].p_vaddr);
            dyn_entries_number = phdr[i].p_memsz / sizeof(Elf64_Custom_Dyn);
            break;
        }
    }

    if (!dyn_addr)
    {
        printf("[ERROR] PT_DYNAMIC segment not found\n");
        return;
    }

    Elf64_Custom_Rela *rela_addr = 0;
    Elf64_Xword rela_size = 0;

    for (size_t i = 0; i < dyn_entries_number; i++)
    {
        if (dyn_addr[i].d_tag == DT_RELA)
        {
            rela_addr = (Elf64_Custom_Rela *)((uintptr_t)base_addr + dyn_addr[i].d_un.d_ptr);
        }
        else if (dyn_addr[i].d_tag == DT_RELASZ)
        {
            rela_size = dyn_addr[i].d_un.d_val / sizeof(Elf64_Custom_Rela);
        }
    }

    if (!rela_addr)
    {
        printf("[INFO] No .rela.dyn found (or empty)\n");
        return;
    }

    // Read RELA entries
    for (size_t i = 0; i < rela_size; i++)
    {
        if (ELF64_R_TYPE(rela_addr[i].r_info) != R_X86_64_RELATIVE && ELF64_R_TYPE(rela_addr[i].r_info) != R_AARCH64_RELATIVE)
            continue;

        Elf64_Addr *reloc_addr = (Elf64_Addr *)((uintptr_t)base_addr + rela_addr[i].r_offset);
        Elf64_Addr reloc_value = (Elf64_Addr)((uintptr_t)base_addr + rela_addr[i].r_addend);
        // Temporarily allow writing
        uintptr_t page = (uintptr_t)reloc_addr & ~(MY_PAGE_SIZE - 1);
        mprotect((void *)page, MY_PAGE_SIZE, PROT_READ | PROT_WRITE);

        *reloc_addr = reloc_value;

        // Restore original protection
        for (int j = 0; j < size; j++)
        {
            if (rela_addr[i].r_offset >= phdr[j].p_vaddr &&
                rela_addr[i].r_offset < phdr[j].p_vaddr + phdr[j].p_memsz)
            {
                int prot = 0;
                prot |= (phdr[j].p_flags & 0x1) ? PROT_EXEC : 0;
                prot |= (phdr[j].p_flags & 0x2) ? PROT_WRITE : 0;
                prot |= (phdr[j].p_flags & 0x4) ? PROT_READ : 0;
                mprotect((void *)page, MY_PAGE_SIZE, prot);
                break;
            }
        }
    }
}
