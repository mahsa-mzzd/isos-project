#ifndef ISOS_LOADER_H
#define ISOS_LOADER_H

#include <stdio.h>
#include "symbol_table.h"

typedef struct {
   
    void* base_addr;  // Base address of the loaded library
    SymbolEntry* symbol_table;  // Pointer to the symbol table export
    SymbolEntry * plt_tabl;  // Pointer to the imported symbol table
    char ** imported_table;  // Pointer to the imported symbol table
    size_t symbol_count;

} Custom_Handle;

struct LibraryInfo {
    SymbolEntry* symbol_table;  // Pointer to the symbol table
    char** imported_names;  // Array of imported function names
    int imported_count;  // Number of imported functions
    int exported_count;  // Number of exported functions
    void **isos_trampoline; // Array of trampolines for imported functions
    void **loader_handle; // Array of handles for imported functions
};

void *my_dlopen(const char *lib_name) ;
void *my_dlsym(Custom_Handle * handle, const char *func_name);
int my_dlset_plt_resolve(Custom_Handle *handle, SymbolEntry *resolve_table);

#endif 
