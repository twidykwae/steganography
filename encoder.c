// encoder.c
// COS232 Steganography Project
// Author: Twidy Kwae
// Date: September 2025

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

static unsigned char set_lsb(unsigned char byte, unsigned char bit) {
    byte &= 0xFE;           // clear LSB
    byte |= (bit & 0x1);    // set LSB to given bit
    return byte;
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr,
                "Usage: %s <input.bmp> <output.bmp> <secret_message>\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    const char *input_path = argv[1];
    const char *output_path = argv[2];
    const char *secret = argv[3];

    // Open input file for reading
    FILE *in = fopen(input_path, "rb");
    if (!in) {
        perror("Error opening input file");
        return EXIT_FAILURE;
    }

    // Open output file for writing
    FILE *out = fopen(output_path, "wb");
    if (!out) {
        perror("Error opening output file");
        fclose(in);
        return EXIT_FAILURE;
    }

    // Read BMP header info
    uint32_t pixel_offset;
    int32_t width, height;

    // Pixel array offset 
    fseek(in, 10, SEEK_SET);
    fread(&pixel_offset, sizeof(uint32_t), 1, in);

    // Width, Height
    fseek(in, 18, SEEK_SET);
    fread(&width, sizeof(int32_t), 1, in);
    fread(&height, sizeof(int32_t), 1, in);

    // Printing required header info
    printf("Pixels start at: %d\n", pixel_offset);
    printf("Width of image: %d\n", width);
    printf("Height of image: %d\n", height);

    // Reset file pointer to beginning
    fseek(in, 0, SEEK_SET);

    // Copy header to output unchanged
    for (uint32_t i = 0; i < pixel_offset; i++) {
        int c = fgetc(in);
        if (c == EOF) {
            fprintf(stderr, "Unexpected EOF while copying header\n");
            fclose(in);
            fclose(out);
            return EXIT_FAILURE;
        }
        fputc(c, out);
    }

    // Encode secret message
    size_t msg_len = strlen(secret) + 1; // include null terminator
    size_t total_bits = msg_len * 8;
    size_t bit_index = 0; 

    int ch;
    size_t color_byte_count = 0; // counts RGB bytes 

    while ((ch = fgetc(in)) != EOF) {
        unsigned char byte = (unsigned char)ch;

        // Determine if this byte is an RGB byte (not alpha)
        if ((color_byte_count % 4) != 3 && bit_index < total_bits) {
            // Determing which message byte & bit we’re embedding
            size_t msg_byte_index = bit_index / 8;
            size_t msg_bit_index = bit_index % 8;

            unsigned char msg_byte = (unsigned char)secret[msg_byte_index];
            unsigned char msg_bit = (msg_byte >> msg_bit_index) & 0x1;

            byte = set_lsb(byte, msg_bit);

            bit_index++;
        }

        fputc(byte, out);
        color_byte_count++;
    }

    fclose(in);
    fclose(out);

    if (bit_index < total_bits) {
        fprintf(stderr,
                "Warning: message truncated, not enough pixels to embed.\n");
    }

    return EXIT_SUCCESS;
}

