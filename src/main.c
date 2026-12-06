/*
 * main.c  (Person B)
 *
 * Command-line entry point.
 *
 *   huff compress   <input.txt>  <output.huff> [report.json]
 *   huff decompress <input.huff> <output.txt>  [report.json]
 *
 * Exit code 0 = success, 1 = error (message printed on stderr).
 * server.py relies on this: exit code 1 -> HTTP 400 with the stderr text.
 */
#include <stdio.h>
#include <string.h>
#include "huffman.h"

/* Shows how to use the program. */
static void print_usage(const char *program)
{
    fprintf(stderr,
            "Usage:\n"
            "  %s compress   <input.txt>  <output.huff> [report.json]\n"
            "  %s decompress <input.huff> <output.txt>  [report.json]\n",
            program, program);
}

/* Returns just the file name part of a path: "samples/a.txt" -> "a.txt".
   Handles both '/' and Windows '\' separators. */
static const char *base_name(const char *path)
{
    const char *name = path;
    for (const char *p = path; *p != '\0'; p++) {
        if (*p == '/' || *p == '\\') {
            name = p + 1;
        }
    }
    return name;
}

/* Runs compression and (optionally) writes the JSON report. */
static int run_compress(const char *in_path, const char *out_path, const char *report_path)
{
    /* `static` because the struct is big (the codes table alone is 64 KB);
       static memory is not on the stack. memset makes every pointer NULL. */
    static CompressResult r;
    memset(&r, 0, sizeof(r));

    if (compress_file(in_path, out_path, &r) != 0) {
        fprintf(stderr, "Error: could not compress '%s'\n", in_path);
        free_compress_result(&r);
        return 1;
    }

    printf("Compressed %lu bytes -> %lu bytes (payload %lu bytes)\n",
           (unsigned long)r.original_bytes, (unsigned long)r.total_bytes,
           (unsigned long)r.payload_bytes);
    printf("Entropy %.4f bits/byte, average code length %.4f bits/byte\n",
           r.entropy, r.avg_bits);

    int status = 0;
    if (report_path != NULL &&
        write_compress_json(report_path, base_name(in_path), &r) != 0) {
        fprintf(stderr, "Error: could not write report '%s'\n", report_path);
        status = 1;
    }

    free_compress_result(&r);
    return status;
}

/* Runs decompression and (optionally) writes the JSON report. */
static int run_decompress(const char *in_path, const char *out_path, const char *report_path)
{
    static DecompressResult r;
    char err[256] = "";

    if (decompress_file(in_path, out_path, &r, err, sizeof(err)) != 0) {
        fprintf(stderr, "Error: %s\n", err);
        free_decompress_result(&r);
        return 1;
    }

    printf("Restored %lu bytes from %lu bytes\n",
           (unsigned long)r.restored_bytes, (unsigned long)r.compressed_bytes);

    int status = 0;
    if (report_path != NULL &&
        write_decompress_json(report_path, base_name(in_path), &r) != 0) {
        fprintf(stderr, "Error: could not write report '%s'\n", report_path);
        status = 1;
    }

    free_decompress_result(&r);
    return status;
}

int main(int argc, char *argv[])
{
    /* argv[0] = program, [1] = mode, [2] = input, [3] = output, [4] = report (optional) */
    if (argc != 4 && argc != 5) {
        print_usage(argv[0]);
        return 1;
    }

    const char *mode = argv[1];
    const char *in_path = argv[2];
    const char *out_path = argv[3];
    const char *report_path = (argc == 5) ? argv[4] : NULL;

    if (strcmp(mode, "compress") == 0) {
        return run_compress(in_path, out_path, report_path);
    }
    if (strcmp(mode, "decompress") == 0) {
        return run_decompress(in_path, out_path, report_path);
    }

    fprintf(stderr, "Error: unknown mode '%s'\n", mode);
    print_usage(argv[0]);
    return 1;
}
