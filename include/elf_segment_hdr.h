#ifndef SEGMENT_UTILS_H
#define SEGMENT_UTILS_H

#include <stdio.h> 
#include <stdint.h>
#include "elf_exec_hdr.h" 

#define PT_DYNAMIC  2 

typedef struct {
    uint32_t p_type; //p_type tells us if it’s a PT_LOAD segment or not
    uint32_t p_flags; //p_flags tells us if it’s readable, writable, executable
    uint64_t p_offset; //p_offset is the offset in the file where the segment starts
    uint64_t p_vaddr; //p_vaddr is the virtual address in memory where the segment will be loaded
    uint64_t p_paddr; //p_paddr is the physical address in memory where the segment will be loaded
    uint64_t p_filesz; //p_filesz is the size of the segment in the file
    uint64_t p_memsz; //p_memsz is the size of the segment in memory
    uint64_t p_align; //p_align is the alignment of the segment
} Elf64_Custom_Phdr;

size_t find_pt_load_segments(int fd, Elf64_Custom_Ehdr *ehdr, Elf64_Custom_Phdr **phdr, int *size);
void print_program_headers(int fd);


#endif
