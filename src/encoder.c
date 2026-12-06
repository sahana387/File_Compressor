/*
 * encoder.c (Person A)
 *
 * Writes a self-contained .huff file:
 *   magic[4] | original size u32 LE | symbol count u16 LE
 *   | (symbol u8 + frequency u32 LE) * k | packed MSB-first payload
 *
 * Bits are written directly to the output FILE. The final partial byte is
 * padded with zeroes in its least-significant positions.
 */
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "huffman.h"

typedef struct {
    FILE *file;
    uint8_t current_byte;
    unsigned int bits_in_byte;
    size_t bytes_written;
    int failed;
} BitWriter;

static int write_byte(FILE *file, uint8_t value)
{
    return fputc((int)value, file) == EOF ? -1 : 0;
}

static int put_u16(FILE *file, uint16_t value)
{
    if (write_byte(file, (uint8_t)(value & 0xffu)) != 0 ||
        write_byte(file, (uint8_t)((value >> 8) & 0xffu)) != 0) {
        return -1;
    }
    return 0;
}

static int put_u32(FILE *file, uint32_t value)
{
    for (unsigned int shift = 0; shift < 32; shift += 8) {
        if (write_byte(file, (uint8_t)((value >> shift) & 0xffu)) != 0) {
            return -1;
        }
    }
    return 0;
}

static void bw_init(BitWriter *writer, FILE *file)
{
    writer->file = file;
    writer->current_byte = 0;
    writer->bits_in_byte = 0;
    writer->bytes_written = 0;
    writer->failed = 0;
}

/* Appends one bit, most-significant bit first. */
static void bw_write_bit(BitWriter *writer, unsigned int bit)
{
    if (writer->failed) {
        return;
    }

    writer->current_byte = (uint8_t)((writer->current_byte << 1) | (bit & 1u));
    ++writer->bits_in_byte;

    if (writer->bits_in_byte == 8) {
        if (write_byte(writer->file, writer->current_byte) != 0) {
            writer->failed = 1;
            return;
        }
        ++writer->bytes_written;
        writer->current_byte = 0;
        writer->bits_in_byte = 0;
    }
}

/* Flushes a partial byte by shifting its bits into the high positions. */
static void bw_flush(BitWriter *writer)
{
    if (writer->failed || writer->bits_in_byte == 0) {
        return;
    }

    writer->current_byte = (uint8_t)(
        writer->current_byte << (8u - writer->bits_in_byte));

    if (write_byte(writer->file, writer->current_byte) != 0) {
        writer->failed = 1;
        return;
    }

    ++writer->bytes_written;
    writer->current_byte = 0;
    writer->bits_in_byte = 0;
}

static int write_header(FILE *file, uint32_t original_size,
                        const uint32_t freq[MAX_SYMBOLS], uint16_t symbol_count)
{
    if (fwrite("HUFF", 1, 4, file) != 4 ||
        put_u32(file, original_size) != 0 ||
        put_u16(file, symbol_count) != 0) {
        return -1;
    }

    for (int symbol = 0; symbol < MAX_SYMBOLS; ++symbol) {
        if (freq[symbol] != 0) {
            if (write_byte(file, (uint8_t)symbol) != 0 ||
                put_u32(file, freq[symbol]) != 0) {
                return -1;
            }
        }
    }
    return 0;
}

int compress_file(const char *in_path, const char *out_path, CompressResult *r)
{
    uint8_t *input = NULL;
    size_t input_size = 0;
    uint16_t symbol_count = 0;
    size_t header_size;
    FILE *output = NULL;
    BitWriter writer;
    int success = 0;

    if (in_path == NULL || out_path == NULL || r == NULL) {
        return -1;
    }

    memset(r, 0, sizeof(*r));

    input = read_file(in_path, &input_size);
    if (input == NULL) {
        return -1;
    }

    /* The agreed on-disk header stores original size in exactly 32 bits. */
    if (input_size > UINT32_MAX) {
        free(input);
        return -1;
    }

    r->original_bytes = input_size;
    count_frequencies(input, input_size, r->freq);

    for (int symbol = 0; symbol < MAX_SYMBOLS; ++symbol) {
        if (r->freq[symbol] != 0) {
            ++symbol_count;
        }
    }

    if (symbol_count > 0) {
        r->root = build_huffman_tree(r->freq, &r->steps, &r->step_count);
        if (r->root == NULL) {
            free(input);
            free_compress_result(r);
            return -1;
        }
        build_code_table(r->root, r->codes);
    }

    r->entropy = shannon_entropy(r->freq, input_size);
    r->avg_bits = average_code_length(r->freq, r->codes, input_size);

    r->preview_len = (int)(input_size < PREVIEW_LEN ? input_size : PREVIEW_LEN);
    if (r->preview_len > 0) {
        memcpy(r->preview, input, (size_t)r->preview_len);
    }

    header_size = 10u + (size_t)symbol_count * 5u;
    output = fopen(out_path, "wb");
    if (output == NULL) {
        free(input);
        free_compress_result(r);
        return -1;
    }

    if (write_header(output, (uint32_t)input_size, r->freq, symbol_count) != 0) {
        goto cleanup;
    }

    bw_init(&writer, output);

    for (size_t i = 0; i < input_size; ++i) {
        const char *code = r->codes[input[i]];
        if (code[0] == '\0') {
            goto cleanup;
        }
        for (size_t bit_index = 0; code[bit_index] != '\0'; ++bit_index) {
            bw_write_bit(&writer, (unsigned int)(code[bit_index] == '1'));
            if (writer.failed) {
                goto cleanup;
            }
        }
    }

    bw_flush(&writer);
    if (writer.failed) {
        goto cleanup;
    }

    r->payload_bytes = writer.bytes_written;
    if (header_size > SIZE_MAX - r->payload_bytes) {
        goto cleanup;
    }
    r->total_bytes = header_size + r->payload_bytes;

    if (fclose(output) != 0) {
        output = NULL;
        goto cleanup;
    }
    output = NULL;
    success = 1;

cleanup:
    if (output != NULL && fclose(output) != 0) {
        success = 0;
    }
    free(input);

    if (!success) {
        remove(out_path);
        free_compress_result(r);
        return -1;
    }
    return 0;
}

void free_compress_result(CompressResult *r)
{
    if (r == NULL) {
        return;
    }

    free(r->steps);
    r->steps = NULL;
    r->step_count = 0;

    free_huffman_tree(r->root);
    r->root = NULL;

    memset(r->freq, 0, sizeof(r->freq));
    memset(r->codes, 0, sizeof(r->codes));
    memset(r->preview, 0, sizeof(r->preview));
    r->preview_len = 0;
    r->original_bytes = 0;
    r->payload_bytes = 0;
    r->total_bytes = 0;
    r->entropy = 0.0;
    r->avg_bits = 0.0;
}
