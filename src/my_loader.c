#include <stdio.h>
#include <stdlib.h>
#include "../include/isos_loader.h"
#include <argp.h>
#include "../include/loader_memory.h"
#include "../include/elf_dynamic.h"
#include "symbol_table.h"
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include "isos-support.h"
#include "symbol_table.h"

#define MAX_IMPORTS 128
void *pltgot_entries[MAX_IMPORTS]
    __attribute__((section(".my_pltgot"), aligned(sizeof(void *)))) = {0};

void relocate_library_info(void *base_addr, struct LibraryInfo *my_library)
{

    if (!base_addr || !my_library)
    {
        printf("Invalid arguments to relocate_library_info\n");
        return;
    }
    

    // Relocate symbol table pointer
    my_library->symbol_table = (SymbolEntry *)((uintptr_t)base_addr + (uintptr_t)my_library->symbol_table);

    // Relocate each symbol entry
    for (int i = 0; i < my_library->exported_count && my_library->symbol_table[i].name != NULL; i++)
    {
        // Relocate function pointer
        my_library->symbol_table[i].func_ptr =
            (void *)((uintptr_t)base_addr + (uintptr_t)my_library->symbol_table[i].func_ptr);

        // Relocate name pointer
        my_library->symbol_table[i].name =
            (const char *)((uintptr_t)base_addr + (uintptr_t)my_library->symbol_table[i].name);
    }

    // Relocate imported names array
    if (my_library->imported_names)
    {
        my_library->imported_names =
            ( char **)((uintptr_t)base_addr + (uintptr_t)my_library->imported_names);

        // Relocate each imported name string
        for (int i = 0; i < my_library->imported_count; i++)
        {
            if (my_library->imported_names[i])
            {
                my_library->imported_names[i] =
                    (char *)((uint8_t *)base_addr + (uintptr_t)my_library->imported_names[i]);
            }
        }
    }

    // Relocate trampoline pointers if they exist
    if (my_library->isos_trampoline)
    {
        my_library->isos_trampoline =
            (void **)((uintptr_t)base_addr + (uintptr_t)my_library->isos_trampoline);

        for (int i = 0; i < my_library->imported_count; i++)
        {
            if (my_library->isos_trampoline[i])
            {
                my_library->isos_trampoline[i] =
                    (void *)((uint8_t *)base_addr + (uintptr_t)my_library->isos_trampoline[i]);
            }
        }
    }

    // Relocate loader handles if they exist
    if (my_library->loader_handle)
    {
        my_library->loader_handle =
            (void **)((uintptr_t)base_addr + (uintptr_t)my_library->loader_handle);

        for (int i = 0; i < my_library->imported_count; i++)
        {
            if (my_library->loader_handle[i])
            {
                my_library->loader_handle[i] =
                    (void *)((uintptr_t)base_addr + (uintptr_t)my_library->loader_handle[i]);
            }
        }
    }

    // Relocate imported table if it exists
    if (my_library->loader_handle.imported_table)
    {
        my_library->imported_table =
            (char **)((uintptr_t)base_addr + (uintptr_t)my_library->imported_table);

        for (int i = 0; i < my_library->imported_count; i++)
        {
            if (my_library->imported_table[i])
            {
                my_library->imported_table[i] =
                    (char *)((uintptr_t)base_addr + (uintptr_t)my_library->imported_table[i]);
            }
        }
    }

    // Relocate PLT table if it exists
    if (my_library->plt_tabl)
    {
        my_library->plt_tabl =
            (SymbolEntry *)((uintptr_t)base_addr + (uintptr_t)my_library->plt_tabl);

        for (int i = 0; i < my_library->imported_count; i++)
        {
            if (my_library->plt_tabl[i].name)
            {
                my_library->plt_tabl[i].name =
                    (const char *)((uintptr_t)base_addr + (uintptr_t)my_library->plt_tabl[i].name);
            }

            if (my_library->plt_tabl[i].func_ptr)
            {
                my_library->plt_tabl[i].func_ptr =
                    (void *)((uintptr_t)base_addr + (uintptr_t)my_library->plt_tabl[i].func_ptr);
            }
        }
    }
    
}

/**
 * @brief The function isos_trampoline() is called by the PLT section
 * entry for each imported symbol inside the DL library.
 */
void isos_trampoline();
asm(".pushsection .text,\"ax\",\"progbits\""
    "\n"
    "isos_trampoline:"
    "\n" POP_S(REG_ARG_1) "\n" POP_S(REG_ARG_2) "\n" PUSH_STACK_STATE "\n" CALL(loader_plt_resolver) "\n" POP_STACK_STATE "\n" JMP_REG(REG_RET) "\n"
                                                                                                                                                ".popsection"
                                                                                                                                                "\n");

/**
 * @param handler  : the loader handler returned by my_dlopen().
 * @param import_id: the identifier of the function to be called
 *                   from the imported symbol table.
 * @return the address of the function to be called by the trampoline.
 */

// extern void *pltgot_entries[];

void *loader_plt_resolver(void *handler, int import_id)
{
    printf("[DEBUG] Entering loader_plt_resolver with handler: %p, import_id: %d\n", handler, import_id);

    // If already resolved, return directly
    if (pltgot_entries[import_id])
    {
        printf("[DEBUG] Address already resolved for import_id %d: %p\n", import_id, pltgot_entries[import_id]);
        return pltgot_entries[import_id];
    }

    const char *name = get_symbol_name(handler, import_id);
    if (!name)
    {
        printf("[ERROR] Failed to get symbol name for import_id %d\n", import_id);
        return NULL;
    }
    printf("[DEBUG] Resolved symbol name for import_id %d: %s\n", import_id, name);

    void *address = resolve_symbol(handler, name);
    if (!address)
    {
        printf("[ERROR] Failed to resolve symbol %s for import_id %d\n", name, import_id);
        return NULL;
    }
    printf("[DEBUG] Resolved address for symbol %s: %p\n", name, address);

    // Cache resolved address in GOT
    pltgot_entries[import_id] = (void*) address;
    printf("[DEBUG] Cached address %p in GOT for import_id %d\n", address, import_id);

    return address;
}

int my_dlset_plt_resolve(Custom_Handle *handle, SymbolEntry *plt_resolve)
{
    if (!handle || !plt_resolve)
    {
        printf("[ERROR] Invalid handle or plt_resolve\n");
        return -1;
    }

    handle->plt_tabl = plt_resolve;
    printf("[INFO] PLT resolve set successfully\n");
    return 0;
}

void *my_dlopen(const char *lib_name)
{
    Custom_Handle *handle = malloc(sizeof(Custom_Handle));
    if (!handle)
    {
        printf("[ERROR] Memory allocation failed for handle\n");
        return NULL;
    }

    Elf64_Custom_Ehdr ehdr;
    Elf64_Custom_Phdr *phdr;
    int size = 0;

    int file = open(lib_name, O_RDONLY);
    if (file < 0)
    {
        printf("[ERROR] Cannot open file: %s\n", lib_name);
        free(handle);
        return NULL;
    }

    // Map the ELF segments into memory
    void *base_addr = map_segments(file, &ehdr, &phdr, &size);
    if (!base_addr)
    {
        printf("[ERROR] Failed to map segments into memory\n");
        close(file);
        free(handle);
        return NULL;
    }

    // Locate the LibraryInfo structure using the entry point
    struct LibraryInfo *my_library = (struct LibraryInfo *)((uintptr_t)base_addr + ehdr.e_entry);
    printf("[INFO] Library info at ");
    
    // Relocate internal pointers in LibraryInfo
    relocate_library_info(base_addr, my_library);

    SymbolEntry *symbol_table = my_library->symbol_table;
    if (!symbol_table)
    {
        printf("[ERROR] Failed to find symbol table\n");
        close(file);
        free(handle);
        return NULL;
    }

    printf("[INFO] Entry point: %p\n", (void *)ehdr.e_entry);
    printf("[INFO] Loaded symbol table at: %p\n", symbol_table);

    // Apply relocations to mapped segments
    apply_relocations(base_addr, phdr, size);
    printf("[INFO] Applied relocations\n");

    // Print exported symbols
    for (int i = 0; symbol_table[i].name != NULL; i++)
    {
        printf("[INFO] Symbol %d: %s at address %p\n", i, symbol_table[i].name, symbol_table[i].func_ptr);
    }

    // Fill the Custom_Handle structure
    handle->base_addr = base_addr;
    handle->symbol_table = symbol_table;
    handle->imported_table = my_library->imported_names;
    handle->plt_tabl = my_library->loader_handle.plt_tabl;
    handle->symbol_count = my_library->exported_count;

    // Setup trampoline pointer (so the PLT stub can call isos_trampoline)
    if (my_library->isos_trampoline != NULL)
    {
        *(my_library->isos_trampoline) = isos_trampoline;
    }

    // Pass handle to dynamic library (so it can give it back to resolver)
    if (my_library->loader_handle != NULL)
    {
        *(my_library->loader_handle) = handle;
    }

    // Debug: print initial GOT state (should be NULL)
    for (int i = 0; i < my_library->imported_count; i++)
    {
        printf("[DEBUG] GOT[%d] = %p\n", i, pltgot_entries[i]);
    }

    // Debug: confirm first function pointer
    printf("valeur de bar_exported : %p\n", symbol_table[0].func_ptr);
    printf("[INFO] Library loaded at base address: %p\n", base_addr);

    close(file);
    return handle;
}


void *my_dlsym(Custom_Handle *handle, const char *func_name)
{
    if (!handle || !handle->symbol_table)
    {
        printf("[ERROR] Invalid handle or missing symbol table\n");
        return NULL;
    }

    SymbolEntry *symbol_table = handle->symbol_table;

    for (int i = 0; symbol_table[i].name != NULL; i++)
    {
        if (strcmp(symbol_table[i].name, func_name) == 0)
        {
            printf("[INFO] Found function %s at address %p\n",
                   symbol_table[i].name, symbol_table[i].func_ptr);
            return symbol_table[i].func_ptr;
        }
    }

    printf("[ERROR] Symbol %s not found\n", func_name);
    return NULL;
}
