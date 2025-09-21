#include <stdio.h>
#include <stdlib.h>
#include "isos_loader.h"
#include "elf_exec_hdr.h"
#include <argp.h>

// Argument documentation
const char *argp_program_version = "isos_loader 1.0";
const char *argp_program_bug_address = "mahsa.mirzazad@yahoo.com";

// Argument options
static char doc[] = "A program to dynamically load a shared library and call a function.";
static char args_doc[] = "LIBRARY FUNCTION NUM_FUNCTIONS";

// Define options
static struct argp_option options[] = {
    {0}};

// Struct to store arguments
struct arguments
{
    char *library;
    char **function;
    int num_functions;
};

static error_t parse_opt(int key, char *arg, struct argp_state *state)
{
    struct arguments *arguments = state->input;
    switch (key)
    {
    case ARGP_KEY_ARG:
        if (state->arg_num == 0)
        {
            arguments->library = arg;
        }
        else if (state->arg_num == 1)
        {
            arguments->function = malloc(sizeof(char *));
            if (!arguments->function)
            {
                fputs("ERROR: Memory allocation failed\n", stderr);
                return ARGP_ERR_UNKNOWN;
            }
            arguments->function[0] = arg; // Store first function
            arguments->num_functions = 1;
        }
        else
        {
            arguments->function = realloc(arguments->function, (state->arg_num + 1) * sizeof(char *));
            if (!arguments->function)
            {
                fputs("ERROR: Memory reallocation failed\n", stderr);
                free(arguments->function);
                exit(EXIT_FAILURE);
            }
            arguments->function[state->arg_num - 1] = arg;
            arguments->num_functions++;
        }
        break;
    case ARGP_KEY_END:
        if (arguments->num_functions < 1)
        {
            printf("ERROR: No functions specified!\n");
            argp_usage(state);
        }
        break;
    default:
        return ARGP_ERR_UNKNOWN;
    }
    return 0;
}

// Define the argp parser
static struct argp argp = {options, parse_opt, args_doc, doc, 0, 0, 0};
// Added 0, 0, 0 at the end to initialize children, help_filter, and argp_domain

const char *foo_imported()
{
    return "This is foo_imported!";
}

const char *bar_imported()
{
    return "This is bar_imported!";
}

// extern const char *foo_exported();
// extern const char *bar_exported();
// extern const char *foo_imported_ap();
// extern const char *bar_imported_ap();

void xor_encrypt_decrypt(uint8_t *data, size_t size)
{
    for (size_t i = 0; i < size; i++)
    {
        data[i] ^= 0x5A; // XOR_KEY
    }
}
int main(int argc, char **argv)
{
    struct arguments arguments;

    // Parse command-line arguments
    argp_parse(&argp, argc, argv, 0, 0, &arguments);

    const char *original_path = arguments.library;
    const char *decrypted_path = "/tmp/lib.so";

    // === Step 1: Lire le fichier chiffré ===
    FILE *input = fopen(original_path, "rb");
    if (!input)
    {
        perror("[ERROR] Failed to open input file");
        return 1;
    }

    fseek(input, 0, SEEK_END);
    size_t size = ftell(input);
    rewind(input);

    uint8_t *buffer = malloc(size);
    if (!buffer)
    {
        perror("[ERROR] Memory allocation failed");
        fclose(input);
        return 1;
    }

    fread(buffer, 1, size, input);
    fclose(input);

    // === Step 2: Déchiffrer en mémoire et écrire dans /tmp/lib.so ===
    xor_encrypt_decrypt(buffer, size); // Déchiffrement

    FILE *output = fopen(decrypted_path, "wb");
    if (!output)
    {
        perror("[ERROR] Failed to create /tmp/lib.so");
        free(buffer);
        return 1;
    }

    fwrite(buffer, 1, size, output);
    fclose(output);
    free(buffer);

    printf("[INFO] Decrypted copy written to: %s\n", decrypted_path);

    // === Step 3: Charger la version déchiffrée ===
    validate_elf_header(decrypted_path);

    void *handle = my_dlopen(decrypted_path);
    if (!handle)
    {
        printf("Error loading library\n");
        return 1;
    }

    SymbolEntry plt_resolve_table[] = {
        {"foo_imported", (void *)foo_imported},
        {"bar_imported", (void *)bar_imported},
        {NULL, NULL}};

    my_dlset_plt_resolve((Custom_Handle *)handle, plt_resolve_table);

    for (int i = 0; i < arguments.num_functions; i++)
    {
        const char *(*func)() = my_dlsym(handle, arguments.function[i]);
        if (!func)
        {
            return 1;
        }
        printf("Function name: %s\n address: %p\n", arguments.function[i], func);
        printf("test fonction : %s\n", func());
    }

    free(arguments.function);
    free(handle);
    return 0;
}
