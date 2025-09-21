#ifndef symtab_h
#define symtab_h
#include <stdint.h>

//def Elf64_Custom_Shdr 
#define SHN_UNDEF	0		/* Undefined section */
// Define Elf64_Custom_Shdr if it is missing
typedef struct {
    uint32_t sh_name;
    uint32_t sh_type;
    uint64_t sh_flags;
    uint64_t sh_addr;
    uint64_t sh_offset;
    uint64_t sh_size;
    uint32_t sh_link;
    uint32_t sh_info;
    uint64_t sh_addralign;
    uint64_t sh_entsize;
} Elf64_Custom_Shdr;

typedef struct {
    const char* name;
    void* func_ptr;
} SymbolEntry;

const char *get_symbol_name(void *handle, int id);

void *resolve_symbol(void *handle, const char *name)    ;

#endif