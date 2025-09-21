#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/elf_exec_hdr.h"

int validate_elf_header(const char *filename) {
    FILE *file = fopen(filename, "rb");
    if (!file) {
        perror("Error opening file");
        return -1;
    }

    Elf64_Custom_Ehdr header;

    // Read ELF header into our structure
    if (fread(&header, 1, sizeof(header), file) != sizeof(header)) {
        perror("Error reading ELF header");
        fclose(file);
        return -1;
    }

    // Check Magic Number (First 4 bytes must be 0x7F 'E' 'L' 'F')
    if (header.e_ident[0] != 0x7F || 
        header.e_ident[1] != 'E' ||
        header.e_ident[2] != 'L' ||
        header.e_ident[3] != 'F') {
        printf("Error: Not a valid ELF file.\n");
        fclose(file);
        return -1;
    }

    // Check Architecture (Must be 64-bit)
    if (header.e_ident[4] != 2) {  // 1 = 32-bit, 2 = 64-bit
        printf("Error: ELF file is not 64-bit.\n");
        fclose(file);
        return -1;
    }

    // Check File Type (Must be a Shared Object)
    if (header.e_type != 3) {  // 3 = ET_DYN (Shared Library)
        printf("Error: ELF file is not a shared library.\n");
        fclose(file);
        return -1;
    }

    // Validate ELF Header Size
    if (header.e_ehsize != sizeof(Elf64_Custom_Ehdr)) {
        printf("Error: Incorrect ELF header size.\n");
        fclose(file);
        return -1;
    }

    // Check Number of Program Headers
    if (header.e_phnum == 0) {
        printf("Error: No program headers found.\n");
        fclose(file);
        return -1;
    }

    printf("ELF header is valid.\n");

    fclose(file);
    return 0;
}
