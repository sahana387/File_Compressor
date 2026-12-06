/*
 * huffman.h  (SHARED: Person A + Person B)
 *
 * The "contract" between all C files: every struct and every function
 * prototype lives here. If you change something here, tell your partner.
 */
#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

#define MAX_SYMBOLS  256    /* a byte has 256 possible values (0..255)   */
#define MAX_CODE_LEN 256    /* longest code is 255 bits, +1 for '\0'     */
#define PREVIEW_LEN  32     /* how many input bytes the bit preview shows */

/* ======================= Huffman tree ======================= */

/* One node of the tree. A leaf has symbol 0..255 and no children.
   An internal node has symbol -1 and always has BOTH children. */
typedef struct HuffmanNode {
    uint32_t freq;                  /* how many bytes are under this node        */
    int symbol;                     /* 0..255 for a leaf, -1 for internal node   */
    int id;                         /* unique number: leaves 0..k-1, then k, k+1 */
    struct HuffmanNode *left;       /* follow this on bit 0 */
    struct HuffmanNode *right;      /* follow this on bit 1 */
} HuffmanNode;

HuffmanNode *new_node(uint32_t freq, int symbol, int id,
                      HuffmanNode *left, HuffmanNode *right);   /* uses malloc */
void free_huffman_tree(HuffmanNode *root);                     /* post-order free, NULL is ok */

/* ======================= Min-heap ======================= */
/* Priority is (frequency, id), ascending; ids make equal-frequency ties stable. */

typedef struct {
    HuffmanNode **items;            /* malloc'd array of node pointers */
    int size;                       /* how many items are in the heap  */
    int capacity;                   /* how many items fit in the array */
} MinHeap;

MinHeap     *heap_create(int capacity);
void         heap_push(MinHeap *h, HuffmanNode *node);
HuffmanNode *heap_pop(MinHeap *h);
void         heap_free(MinHeap *h);         /* frees the array, NOT the nodes */

/* ======================= Merge steps (for playback) ======================= */

typedef struct {
    HuffmanNode *left;              /* 1st node popped (smallest)  */
    HuffmanNode *right;             /* 2nd node popped             */
    HuffmanNode *merged;            /* new parent pushed back      */
    int heap_ids[MAX_SYMBOLS];      /* ids in the heap after push  */
    int heap_size;
} MergeStep;

/* Builds the tree from freq[]. If steps != NULL, *steps receives a malloc'd
   array of merges and *step_count its length (caller frees it).
   Returns the root, or NULL if every frequency is 0 (empty file). */
HuffmanNode *build_huffman_tree(const uint32_t freq[MAX_SYMBOLS],
                                MergeStep **steps, int *step_count);

/* ======================= Frequencies & codes ======================= */

void   count_frequencies(const uint8_t *data, size_t n, uint32_t freq[MAX_SYMBOLS]);
void   build_code_table(const HuffmanNode *root, char codes[MAX_SYMBOLS][MAX_CODE_LEN]);
double shannon_entropy(const uint32_t freq[MAX_SYMBOLS], size_t total);
double average_code_length(const uint32_t freq[MAX_SYMBOLS],
                           char codes[MAX_SYMBOLS][MAX_CODE_LEN], size_t total);

/* ======================= Results (given to json_export.c) ======================= */

typedef struct {
    uint32_t freq[MAX_SYMBOLS];
    char codes[MAX_SYMBOLS][MAX_CODE_LEN];
    HuffmanNode *root;
    MergeStep *steps;               /* malloc'd, step_count entries */
    int step_count;
    uint8_t preview[PREVIEW_LEN];   /* first bytes of the input, for the bit preview */
    int preview_len;
    size_t original_bytes;          /* size of the input file             */
    size_t payload_bytes;           /* packed Huffman bits only           */
    size_t total_bytes;             /* header + payload = .huff file size */
    double entropy;                 /* Shannon entropy, bits per byte     */
    double avg_bits;                /* average Huffman code length        */
} CompressResult;

typedef struct {
    uint32_t freq[MAX_SYMBOLS];
    char codes[MAX_SYMBOLS][MAX_CODE_LEN];
    HuffmanNode *root;
    size_t compressed_bytes;        /* size of the .huff file        */
    size_t restored_bytes;          /* size of the restored .txt     */
} DecompressResult;

/* ---------- Person A: encoder.c ---------- */
int  compress_file(const char *in_path, const char *out_path, CompressResult *r);  /* 0 = ok */
void free_compress_result(CompressResult *r);

/* ---------- Person B: decoder.c ---------- */
int  decompress_file(const char *in_path, const char *out_path,
                     DecompressResult *r, char *err, size_t err_size);              /* 0 = ok */
void free_decompress_result(DecompressResult *r);

/* ---------- Person B: json_export.c ---------- */
int write_compress_json(const char *path, const char *file_name, const CompressResult *r);
int write_decompress_json(const char *path, const char *file_name, const DecompressResult *r);

/* ---------- Person B: file_util.c ---------- */
uint8_t *read_file(const char *path, size_t *size);            /* malloc'd, caller frees */
int      write_file(const char *path, const uint8_t *data, size_t size);  /* 0 = ok */

#endif
