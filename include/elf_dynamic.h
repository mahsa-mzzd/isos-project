#ifndef ELF_DYNAMIC_H
#define ELF_DYNAMIC_H
#define R_X86_64_RELATIVE 8
#define R_AARCH64_RELATIVE 1027 
#define ELF64_R_TYPE(info) ((uint32_t)(info)) // Extract type and symbol index from r_info
#define ELF64_R_SYM(info)  ((uint32_t)((info) >> 32))

#include <stdint.h>
#include "elf_exec_hdr.h"
#include "elf_segment_hdr.h"
#include "elf_dynamic.h"

// Define Elf64_Sxword as a signed 64-bit integer
typedef int64_t Elf64_Sxword;
typedef uint64_t Elf64_Addr;  // Address type
typedef uint64_t Elf64_Off;   // Offset type
typedef uint64_t Elf64_Xword; // Unsigned 64-bit integer

// Dynamic entry tags (only the ones we need for now)
#define DT_NULL     0   // End of dynamic section
#define DT_RELA     7   // Address of .rela.dyn section
#define DT_RELASZ   8   // Size (in bytes) of .rela.dyn section
#define DT_RELENT   9   // Size of one Rela entry
#define DT_RELAENT  9   // Same as above (some use this instead)
#define DT_PLTGOT   3   // Global offset table, if needed later

typedef struct {
    int64_t d_tag;     // Dynamic entry type (DT_RELA, DT_RELASZ)
    union {
        uint64_t d_val; // Integer value
        uint64_t d_ptr; // Address value
    } d_un;
} Elf64_Custom_Dyn;

typedef struct {
    Elf64_Addr r_offset;    // Address to relocate
    Elf64_Xword r_info;     // Relocation type and symbol index
    Elf64_Sxword r_addend;  // Addend (used in RELA)
} Elf64_Custom_Rela;

void apply_relocations(void *base_addr, Elf64_Custom_Phdr phdr[], int size);
#endif 