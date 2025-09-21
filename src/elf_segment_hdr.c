
#include "../include/elf_segment_hdr.h"
#include "../include/elf_exec_hdr.h"
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>

#define PT_LOAD 1 // The value for PT_LOAD type
size_t find_pt_load_segments(int fd, Elf64_Custom_Ehdr *ehdr, Elf64_Custom_Phdr **phdr, int *size)
{
    if (read(fd, ehdr, sizeof(Elf64_Custom_Ehdr)) != sizeof(Elf64_Custom_Ehdr))
    {
        printf("[ERROR] Failed to read ELF header\n");
        close(fd);
        return (size_t)-1;  // Utilisation de (size_t)-1 pour les erreurs
    }

    // Vérification de la taille de l'en-tête
    if (sizeof(Elf64_Custom_Phdr) != ehdr->e_phentsize)
    {
        printf("[ERROR] Program header size mismatch! Expected %zu, got %u\n", 
               sizeof(Elf64_Custom_Phdr), ehdr->e_phentsize);
        close(fd);
        return (size_t)-1;
    }

    // Positionnement au début des en-têtes de programme
    if (lseek(fd, ehdr->e_phoff, SEEK_SET) == -1)
    {
        printf("[ERROR] Failed to seek to program headers\n");
        close(fd);
        return (size_t)-1;
    }

    printf("Scanning for PT_LOAD segments...\n");

    Elf64_Custom_Phdr *phdrp = malloc(ehdr->e_phnum * sizeof(Elf64_Custom_Phdr));
    if (!phdrp) {
        printf("[ERROR] Memory allocation failed\n");
        close(fd);
        return (size_t)-1;
    }

    int pt_load_count = 0;
    uint64_t first_vaddr = 0, last_vaddr = 0;
    uint64_t previous_vaddr = 0;
    int first = 1;

    for (int i = 0; i < ehdr->e_phnum; i++)
    {
        if (read(fd, &phdrp[i], sizeof(Elf64_Custom_Phdr)) != sizeof(Elf64_Custom_Phdr))
        {
            printf("[ERROR] Failed to read program header %d\n", i);
            close(fd);
            free(phdrp);
            return (size_t)-1;
        }

        if (phdrp[i].p_type == PT_LOAD)
        {
            if (first)
            {
                first_vaddr = phdrp[i].p_vaddr;
                last_vaddr = phdrp[i].p_vaddr + phdrp[i].p_memsz;
                first = 0;
            }
            else
            {
                // Vérification de l'ordre croissant
                if (phdrp[i].p_vaddr < previous_vaddr)
                {
                    printf("[ERROR] PT_LOAD segments are not in ascending order!\n");
                    close(fd);
                    free(phdrp);
                    return (size_t)-1;
                }
                
                // Vérification du chevauchement
                if (phdrp[i].p_vaddr < last_vaddr)
                {
                    printf("[ERROR] PT_LOAD segments overlap!\n");
                    close(fd);
                    free(phdrp);
                    return (size_t)-1;
                }
                
                last_vaddr = phdrp[i].p_vaddr + phdrp[i].p_memsz;
            }
            
            previous_vaddr = phdrp[i].p_vaddr;
            pt_load_count++;
        }
    }

    if (pt_load_count == 0)
    {
        printf("[ERROR] No PT_LOAD segments found!\n");
        close(fd);
        free(phdrp);
        return (size_t)-1;
    }

    // Vérification que le premier segment couvre les en-têtes
    if (first_vaddr > ehdr->e_phoff)
    {
        printf("[ERROR] First PT_LOAD does not cover the headers! (vaddr: 0x%lx, phoff: 0x%lx)\n",
               first_vaddr, ehdr->e_phoff);
        close(fd);
        free(phdrp);
        return (size_t)-1;
    }

    *phdr = phdrp;
    *size = pt_load_count;
    uint64_t total_mem_size = last_vaddr - first_vaddr;
    
    printf("Found %d PT_LOAD segments. Total memory needed: %lu bytes\n", pt_load_count, total_mem_size);

    return total_mem_size;
}

void print_program_headers(int fd)
{
    Elf64_Custom_Ehdr ehdr;
    if (read(fd, &ehdr, sizeof(Elf64_Custom_Ehdr)) != sizeof(Elf64_Custom_Ehdr))
    {
        printf("[ERROR] Failed to read ELF header\n");
        return;
    }

    if (lseek(fd, ehdr.e_phoff, SEEK_SET) == -1)
    {
        printf("[ERROR] Failed to seek to program headers\n");
        return;
    }

    printf("== Program Headers ==\n");

    for (int i = 0; i < ehdr.e_phnum; ++i)
    {
        Elf64_Custom_Phdr phdr;
        if (read(fd, &phdr, sizeof(Elf64_Custom_Phdr)) != sizeof(Elf64_Custom_Phdr))
        {
            printf("[ERROR] Failed to read header %d\n", i);
            break;
        }

        printf("\nSegment %d:\n", i);
        printf("  Type      : %u\n", phdr.p_type);
        printf("  Flags     : 0x%x\n", phdr.p_flags);
        printf("  Offset    : 0x%lx\n", phdr.p_offset);
        printf("  VAddr     : 0x%lx\n", phdr.p_vaddr);
        printf("  PAddr     : 0x%lx\n", phdr.p_paddr);
        printf("  FileSize  : %lu bytes\n", phdr.p_filesz);
        printf("  MemSize   : %lu bytes\n", phdr.p_memsz);
        printf("  Align     : %lu\n", phdr.p_align);
    }
}
