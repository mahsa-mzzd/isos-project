#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define XOR_KEY 0x5A

void xor_decrypt(uint8_t *data, size_t size) {
    for (size_t i = 0; i < size; i++) {
        data[i] ^= XOR_KEY;
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <library.so.enc>\n", argv[0]);
        return 1;
    }

    const char *input_name = argv[1];
    char output_name[256];

    // Remove ".enc" and write original .so
    if (strstr(input_name, ".enc")) {
        strncpy(output_name, input_name, strlen(input_name) - 4);
        output_name[strlen(input_name) - 4] = '\0';
    } else {
        printf("[ERROR] Input file must end with .enc\n");
        return 1;
    }

    FILE *input = fopen(input_name, "rb");
    if (!input) {
        perror("Error opening input file");
        return 1;
    }

    fseek(input, 0, SEEK_END);
    size_t size = ftell(input);
    rewind(input);

    uint8_t *data = malloc(size);
    if (!data) {
        perror("Memory allocation failed");
        fclose(input);
        return 1;
    }

    fread(data, 1, size, input);
    fclose(input);

    xor_decrypt(data, size);

    FILE *output = fopen(output_name, "wb");
    if (!output) {
        perror("Error opening output file");
        free(data);
        return 1;
    }

    fwrite(data, 1, size, output);
    fclose(output);
    free(data);

    printf("[INFO] Decrypted file written to: %s\n", output_name);
    return 0;
}
