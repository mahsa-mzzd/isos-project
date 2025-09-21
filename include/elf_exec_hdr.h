#ifndef PARSE_ELF_HEADER_H
#define PARSE_ELF_HEADER_H

#include <stdint.h>

#define EI_NIDENT 16  // Size of ELF Magic Number


typedef struct {
    unsigned char e_ident[EI_NIDENT];  // ELF Magic Number & Class
    uint16_t e_type;       // Object file type
    uint16_t e_machine;    // Architecture type
    uint32_t e_version;    // ELF version
    uint64_t e_entry;      // Entry point virtual address
    uint64_t e_phoff;      // Program header table offset
    uint64_t e_shoff;      // Section header table offset
    uint32_t e_flags;      // Processor-specific flags
    uint16_t e_ehsize;     // ELF header size
    uint16_t e_phentsize;  // Size of program header entry
    uint16_t e_phnum;      // Number of program headers
    uint16_t e_shentsize;  // Size of section header entry
    uint16_t e_shnum;      // Number of section headers
    uint16_t e_shstrndx;   // Section header string table index
} Elf64_Custom_Ehdr;

// Function to validate ELF headers
int validate_elf_header(const char *filename);

#endif  // PARSE_ELF_HEADER_H
