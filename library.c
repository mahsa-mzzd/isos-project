#include <stdio.h>
#include "./include/symbol_table.h"
#include "./include/isos_loader.h"
#include "include/isos-support.h"
void *isos_trampoline = NULL; // This is a pointer to the trampoline function
void *loader_handle = NULL;   // This is a pointer to the loader handle

// These functions exists in isos_loader.c
extern const char *foo_imported();
extern const char *bar_imported();

const char *foo_exported()
{
    return "foo_exported! String literal";
}

const char *bar_exported()
{
    return "bar_exported! String literal";
}

const char *foo_imported_ap()

{ 
    return foo_imported();
}

const char *bar_imported_ap()
{
    return bar_imported();
}

enum
{
    FOO_IMPORTED_ID = 0,
    BAR_IMPORTED_ID = 1
};

char *imported_names[] = {
    "foo_imported",
    "bar_imported",
    NULL};

SymbolEntry my_dynsymb[] = {
    {"foo_exported", foo_exported},
    {"bar_exported", bar_exported},
    {"foo_imported_ap", foo_imported_ap},
    {"bar_imported_ap", bar_imported_ap},
    {NULL, NULL}};

// structure all the info de library
struct LibraryInfo my_library = {
    .symbol_table = my_dynsymb,
    .imported_names = imported_names,
    .imported_count = 2,
    .exported_count = 4,
    .isos_trampoline = &isos_trampoline,
    .loader_handle = &loader_handle};

// PLT_BEGIN
// PLT_ENTRY(0, foo_imported)
// PLT_ENTRY(1, bar_imported)


BONUS_PLT_BEGIN
BONUS_PLT_ENTRY(0, foo_imported)
BONUS_PLT_ENTRY(1, bar_imported)