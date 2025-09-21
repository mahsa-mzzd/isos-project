#include "../include/elf_dynamic.h"  // for SymbolEntry
#include <string.h>  // for strcmp
#include "symbol_table.h"
#include "../include/elf_exec_hdr.h"
#include <stdio.h>
#include <stdlib.h>
#include "isos_loader.h"

const char *get_symbol_name(void *handle, int id) {
    if (!handle) return NULL;
    Custom_Handle *h = (Custom_Handle *)handle;
    if (id < 0 || id >= (int)h->symbol_count) {
        printf("[ERROR] Invalid import ID: %d\n", id);
        return NULL;
    }

   
    return h->imported_table[id] ;
    
}


void *resolve_symbol(void *handle, const char *name)
{
    if (!handle || !name)
    {
        printf("[ERROR] Invalid handle or name\n");
        return NULL;
    }

    Custom_Handle *custom_handle = (Custom_Handle *)handle;
    SymbolEntry *symbol_table = custom_handle->plt_tabl;

    for (int i = 0; symbol_table[i].name != NULL; i++)
    {
        if (strcmp(symbol_table[i].name, name) == 0)
        {
            return symbol_table[i].func_ptr;
        }
    }

    printf("[ERROR] Symbol %s not found\n", name);
    return NULL;
}