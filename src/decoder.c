/*
 * decoder.c  (Person B)
 *
 * Turns a .huff file back into the exact original bytes.
 *
 * .huff layout (see implementation_plan.md):
 *   [4]  magic "HUFF"
 *   [4]  original size      (little-endian uint32)
 *   [2]  symbol count k     (little-endian uint16)
 *   [k * 5] frequency table: 1 byte symbol + 4 byte count
 *   [..] packed Huffman bits, first bit = highest bit of each byte (MSB first)
 *
 * Steps:
 *   1. read the whole file into memory
 *   2. check and read the header + frequency table
 *   3. rebuild the SAME tree with build_huffman_tree() (Person A's function)
 *   4. read bits one by one and walk the tree: 0 = left, 1 = right,
 *      at a leaf output its byte and start again from the root
 */
#include <stdlib.h>
#include <string.h>
#include "huffman.h"

#define HEADER_SIZE 10      /* 4 (magic) + 4 (original size) + 2 (k) */
#define ENTRY_SIZE  5       /* 1 (symbol) + 4 (count)                */

/* ---------------------------------------------------------------- */
/*  BitReader: hands out the bits of a byte array one at a time     */
/* ---------------------------------------------------------------- */

typedef struct {
    const uint8_t *data;    /* the packed bits                          */
    size_t size;            /* number of bytes in data                  */
    size_t byte_pos;        /* which byte we are reading                */
    int bit_pos;            /* which bit of that byte: 0 = MSB, 7 = LSB */
} BitReader;

/* Starts reading at the first bit of `data`. */
static void br_init(BitReader *br, const uint8_t *data, size_t size)
{
    br->data = data;
    br->size = size;
    br->byte_pos = 0;
    br->bit_pos = 0;
}

/* Returns the next bit (0 or 1), or -1 if there are no bits left.
   Example: byte 10110000, bit_pos 2 -> (byte >> 5) & 1 = 1 */
static int br_read_bit(BitReader *br)
{
    if (br->byte_pos >= br->size) {
        return -1;
    }

    int bit = (br->data[br->byte_pos] >> (7 - br->bit_pos)) & 1;

    br->bit_pos++;
    if (br->bit_pos == 8) {     /* finished this byte, move to the next one */
        br->bit_pos = 0;
        br->byte_pos++;
    }
    return bit;
}

/* ---------------------------------------------------------------- */
/*  Small helpers                                                    */
/* ---------------------------------------------------------------- */

/* Rebuilds a 4-byte little-endian number: lowest byte comes first. */
static uint32_t get_u32(const uint8_t *p)
{
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

/* Rebuilds a 2-byte little-endian number. */
static uint16_t get_u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | (p[1] << 8));
}

/* Copies an error message into err (if the caller gave a buffer). */
static void set_error(char *err, size_t err_size, const char *message)
{
    if (err != NULL && err_size > 0) {
        strncpy(err, message, err_size - 1);
        err[err_size - 1] = '\0';
    }
}

/* ---------------------------------------------------------------- */
/*  Header                                                           */
/* ---------------------------------------------------------------- */

/* Checks the header and fills freq[]. On success stores the original size
   and the position where the packed bits start, and returns 0.
   Returns -1 (with a message in err) if the file is not a valid .huff. */
static int parse_header(const uint8_t *data, size_t size,
                        uint32_t *original_size, uint32_t freq[MAX_SYMBOLS],
                        size_t *bits_start, char *err, size_t err_size)
{
    if (size < HEADER_SIZE) {
        set_error(err, err_size, "file is too small to be a .huff file");
        return -1;
    }
    if (memcmp(data, "HUFF", 4) != 0) {
        set_error(err, err_size, "not a .huff file (magic bytes are not HUFF)");
        return -1;
    }

    *original_size = get_u32(data + 4);
    uint16_t k = get_u16(data + 8);

    if (k > MAX_SYMBOLS) {
        set_error(err, err_size, "corrupt header: more than 256 symbols");
        return -1;
    }
    if (size < HEADER_SIZE + (size_t)k * ENTRY_SIZE) {
        set_error(err, err_size, "file is truncated (frequency table is incomplete)");
        return -1;
    }

    memset(freq, 0, MAX_SYMBOLS * sizeof(uint32_t));
    uint64_t total = 0;    /* 64-bit so adding 256 big counts cannot overflow */

    for (int i = 0; i < k; i++) {
        const uint8_t *entry = data + HEADER_SIZE + (size_t)i * ENTRY_SIZE;
        uint8_t symbol = entry[0];
        uint32_t count = get_u32(entry + 1);

        /* Each symbol must appear once, with a count of at least 1. */
        if (count == 0 || freq[symbol] != 0) {
            set_error(err, err_size, "corrupt header: invalid frequency table");
            return -1;
        }
        freq[symbol] = count;
        total += count;
    }

    /* The counts must add up to the original file size. */
    if (total != *original_size) {
        set_error(err, err_size, "corrupt header: frequencies do not match file size");
        return -1;
    }

    *bits_start = HEADER_SIZE + (size_t)k * ENTRY_SIZE;
    return 0;
}

/* ---------------------------------------------------------------- */
/*  Decoding the bits                                                */
/* ---------------------------------------------------------------- */

/* Decodes `count` bytes into out[] by walking the tree once per byte.
   Only for trees with at least 2 leaves (root is an internal node).
   Returns 0 on success, -1 if the bits run out too early. */
static int decode_symbols(const HuffmanNode *root, BitReader *br,
                          uint8_t *out, uint32_t count,
                          char *err, size_t err_size)
{
    for (uint32_t i = 0; i < count; i++) {
        const HuffmanNode *node = root;

        /* Go down until we reach a leaf (symbol != -1). */
        while (node->symbol == -1) {
            int bit = br_read_bit(br);
            if (bit < 0) {
                set_error(err, err_size, "file is truncated (compressed data ended early)");
                return -1;
            }
            node = (bit == 0) ? node->left : node->right;
        }

        out[i] = (uint8_t)node->symbol;
    }
    return 0;
}

/* ---------------------------------------------------------------- */
/*  Public functions                                                 */
/* ---------------------------------------------------------------- */

/* Decompresses in_path (.huff) into out_path. Fills r for the JSON report.
   Returns 0 on success, -1 on error (message in err).
   Always call free_decompress_result(r) afterwards, even on error. */
int decompress_file(const char *in_path, const char *out_path,
                    DecompressResult *r, char *err, size_t err_size)
{
    memset(r, 0, sizeof(*r));     /* root = NULL, all codes = "" */

    /* 1. Read the .huff file. */
    size_t size = 0;
    uint8_t *data = read_file(in_path, &size);
    if (data == NULL) {
        set_error(err, err_size, "cannot read the input file");
        return -1;
    }
    r->compressed_bytes = size;

    /* 2. Header + frequency table. */
    uint32_t original_size = 0;
    size_t bits_start = 0;
    if (parse_header(data, size, &original_size, r->freq, &bits_start,
                     err, err_size) != 0) {
        free(data);
        return -1;
    }

    /* 3. Rebuild the same tree the encoder used (NULL for an empty file). */
    r->root = build_huffman_tree(r->freq, NULL, NULL);
    if (r->root != NULL) {
        build_code_table(r->root, r->codes);   /* only for the report/table */
    }

    /* 4. Decode into a new buffer of exactly original_size bytes. */
    uint8_t *out = malloc(original_size > 0 ? original_size : 1);
    if (out == NULL) {
        set_error(err, err_size, "out of memory");
        free(data);
        return -1;
    }

    if (r->root == NULL) {
        /* Empty file: nothing to decode. */
    } else if (r->root->symbol != -1) {
        /* Only one distinct byte (e.g. "aaaa"): the tree is a single leaf,
           so every output byte is that symbol. No bits need reading. */
        memset(out, r->root->symbol, original_size);
    } else {
        BitReader br;
        br_init(&br, data + bits_start, size - bits_start);
        if (decode_symbols(r->root, &br, out, original_size, err, err_size) != 0) {
            free(out);
            free(data);
            return -1;
        }
    }
    free(data);    /* the .huff bytes are not needed any more */

    /* 5. Save the restored file. */
    if (write_file(out_path, out, original_size) != 0) {
        set_error(err, err_size, "cannot write the output file");
        free(out);
        return -1;
    }
    free(out);

    r->restored_bytes = original_size;
    return 0;
}

/* Frees the tree inside r. Safe to call more than once. */
void free_decompress_result(DecompressResult *r)
{
    if (r->root != NULL) {
        free_huffman_tree(r->root);
        r->root = NULL;
    }
}
