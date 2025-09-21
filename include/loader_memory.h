#ifndef LOADER_MEMORY_H
#define LOADER_MEMORY_H

#include "elf_exec_hdr.h"
#include "elf_segment_hdr.h"

void* map_segments(int fd, Elf64_Custom_Ehdr* ehdr, Elf64_Custom_Phdr** phdr, int* size);

#endif
