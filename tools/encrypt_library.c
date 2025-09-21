#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define XOR_KEY 0x5A

void xor_encrypt(uint8_t *data, size_t size) {
    for (size_t i = 0; i < size; i++) {
        data[i] ^= XOR_KEY;
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <library.so>\n", argv[0]);
        return 1;
    }

    const char *input_name = argv[1];
    char output_name[256];
    snprintf(output_name, sizeof(output_name), "%s.enc", input_name);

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

    xor_encrypt(data, size);

    FILE *output = fopen(output_name, "wb");
    if (!output) {
        perror("Error opening output file");
        free(data);
        return 1;
    }

    fwrite(data, 1, size, output);
    fclose(output);
    free(data);

    printf("[INFO] Encrypted file written to: %s\n", output_name);
    return 0;
}
