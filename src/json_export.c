/*
 * json_export.c  (Person B)
 *
 * Writes report.json, which the web page uses to draw everything.
 * We just print text with fprintf - no JSON library needed.
 *
 * Note: MinGW's printf on Windows does not support %zu, so sizes are cast
 * to (unsigned long) and printed with %lu.
 */
#include <string.h>
#include "huffman.h"

/* Prints a string in quotes, escaping " and \ and control characters,
   so a file name like  my "notes".txt  still gives valid JSON. */
static void write_json_string(FILE *f, const char *s)
{
    fputc('"', f);
    for (; *s != '\0'; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') {
            fprintf(f, "\\%c", c);
        } else if (c < 0x20) {
            fprintf(f, "\\u%04x", c);
        } else {
            fputc(c, f);
        }
    }
    fputc('"', f);
}

/* Prints one tree node and, recursively, its children:
   {"id": 5, "freq": 9, "symbol": -1, "left": {...}, "right": {...}}
   A missing child is printed as null. */
static void write_node(FILE *f, const HuffmanNode *node)
{
    if (node == NULL) {
        fprintf(f, "null");
        return;
    }
    fprintf(f, "{\"id\": %d, \"freq\": %lu, \"symbol\": %d, \"left\": ",
            node->id, (unsigned long)node->freq, node->symbol);
    write_node(f, node->left);
    fprintf(f, ", \"right\": ");
    write_node(f, node->right);
    fprintf(f, "}");
}

/* Prints the "symbols" array: one entry per byte value that appears.
   bitsSaved = count * (8 - code length) compared to plain 8-bit bytes
   (it is a double because it can be big or even negative). */
static void write_symbols(FILE *f, const uint32_t freq[MAX_SYMBOLS],
                          const char codes[MAX_SYMBOLS][MAX_CODE_LEN], size_t total)
{
    int first = 1;     /* used to put a comma BETWEEN items only */

    fprintf(f, "  \"symbols\": [");
    for (int b = 0; b < MAX_SYMBOLS; b++) {
        if (freq[b] == 0) {
            continue;
        }
        double probability = (double)freq[b] / (double)total;
        double bits_saved = (double)freq[b] * (8.0 - (double)strlen(codes[b]));

        fprintf(f, "%s\n    {\"byte\": %d, \"count\": %lu, \"probability\": %.6f, "
                   "\"code\": \"%s\", \"bitsSaved\": %.0f}",
                first ? "" : ",", b, (unsigned long)freq[b], probability,
                codes[b], bits_saved);
        first = 0;
    }
    fprintf(f, "\n  ],\n");
}

/* Writes the report for a compression. Returns 0 on success, -1 on error. */
int write_compress_json(const char *path, const char *file_name, const CompressResult *r)
{
    FILE *f = fopen(path, "w");
    if (f == NULL) {
        return -1;
    }

    /* Derived numbers (guarding against division by zero for empty files). */
    double reduction = 0.0, ratio = 0.0, efficiency = 0.0;
    if (r->original_bytes > 0) {
        reduction = 100.0 * (1.0 - (double)r->total_bytes / (double)r->original_bytes);
    }
    if (r->total_bytes > 0) {
        ratio = (double)r->original_bytes / (double)r->total_bytes;
    }
    if (r->avg_bits > 0.0) {
        efficiency = 100.0 * r->entropy / r->avg_bits;
    }

    fprintf(f, "{\n");
    fprintf(f, "  \"mode\": \"compress\",\n");
    fprintf(f, "  \"fileName\": ");
    write_json_string(f, file_name);
    fprintf(f, ",\n");
    fprintf(f, "  \"originalBytes\": %lu,\n", (unsigned long)r->original_bytes);
    fprintf(f, "  \"payloadBytes\": %lu,\n", (unsigned long)r->payload_bytes);
    fprintf(f, "  \"totalBytes\": %lu,\n", (unsigned long)r->total_bytes);
    fprintf(f, "  \"reductionPercent\": %.2f,\n", reduction);
    fprintf(f, "  \"compressionRatio\": %.3f,\n", ratio);
    fprintf(f, "  \"avgBits\": %.4f,\n", r->avg_bits);
    fprintf(f, "  \"entropy\": %.4f,\n", r->entropy);
    fprintf(f, "  \"efficiencyPercent\": %.2f,\n", efficiency);

    write_symbols(f, r->freq, r->codes, r->original_bytes);

    fprintf(f, "  \"tree\": ");
    write_node(f, r->root);
    fprintf(f, ",\n");

    /* Merge steps: ids only. The web page looks up freq/label by id. */
    fprintf(f, "  \"steps\": [");
    for (int i = 0; i < r->step_count; i++) {
        const MergeStep *s = &r->steps[i];
        fprintf(f, "%s\n    {\"left\": %d, \"right\": %d, \"merged\": %d, \"heap\": [",
                i == 0 ? "" : ",", s->left->id, s->right->id, s->merged->id);
        for (int j = 0; j < s->heap_size; j++) {
            fprintf(f, "%s%d", j == 0 ? "" : ", ", s->heap_ids[j]);
        }
        fprintf(f, "]}");
    }
    fprintf(f, "\n  ],\n");

    /* Bit preview: the first few input bytes and their Huffman codes. */
    fprintf(f, "  \"preview\": [");
    for (int i = 0; i < r->preview_len; i++) {
        int b = r->preview[i];
        fprintf(f, "%s\n    {\"byte\": %d, \"code\": \"%s\"}",
                i == 0 ? "" : ",", b, r->codes[b]);
    }
    fprintf(f, "\n  ]\n");
    fprintf(f, "}\n");

    return fclose(f) == 0 ? 0 : -1;
}

/* Writes the report for a decompression. Returns 0 on success, -1 on error. */
int write_decompress_json(const char *path, const char *file_name, const DecompressResult *r)
{
    FILE *f = fopen(path, "w");
    if (f == NULL) {
        return -1;
    }

    fprintf(f, "{\n");
    fprintf(f, "  \"mode\": \"decompress\",\n");
    fprintf(f, "  \"fileName\": ");
    write_json_string(f, file_name);
    fprintf(f, ",\n");
    fprintf(f, "  \"compressedBytes\": %lu,\n", (unsigned long)r->compressed_bytes);
    fprintf(f, "  \"restoredBytes\": %lu,\n", (unsigned long)r->restored_bytes);

    write_symbols(f, r->freq, r->codes, r->restored_bytes);

    fprintf(f, "  \"tree\": ");
    write_node(f, r->root);
    fprintf(f, "\n}\n");

    return fclose(f) == 0 ? 0 : -1;
}
