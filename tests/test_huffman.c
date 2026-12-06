/*
 * test_huffman.c  (Person B)
 *
 * Automatic tests. Build and run with:  make test
 *
 * 1. Round-trip tests: for many inputs, check that
 *      decompress(compress(x)) == x   (byte by byte, with memcmp)
 * 2. Failure tests: broken .huff files must be REJECTED (return -1),
 *    never crash and never produce wrong output.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "huffman.h"

#define IN_FILE   "test_input.tmp"
#define HUFF_FILE "test_output.huff.tmp"
#define OUT_FILE  "test_restored.tmp"

static int passed = 0;
static int failed = 0;

/* Prints PASS or FAIL for one test and counts it. */
static void report(const char *name, int ok)
{
    printf("[%s] %s\n", ok ? "PASS" : "FAIL", name);
    if (ok) {
        passed++;
    } else {
        failed++;
    }
}

/* Writes data to IN_FILE, compresses it, decompresses it, and checks
   that the restored file has exactly the same bytes. */
static void round_trip(const char *name, const uint8_t *data, size_t size)
{
    static CompressResult cr;
    static DecompressResult dr;
    char err[256] = "";
    int ok = 0;

    memset(&cr, 0, sizeof(cr));

    if (write_file(IN_FILE, data, size) == 0 &&
        compress_file(IN_FILE, HUFF_FILE, &cr) == 0 &&
        decompress_file(HUFF_FILE, OUT_FILE, &dr, err, sizeof(err)) == 0) {

        size_t restored_size = 0;
        uint8_t *restored = read_file(OUT_FILE, &restored_size);
        if (restored != NULL) {
            ok = (restored_size == size) &&
                 (size == 0 || memcmp(restored, data, size) == 0);
            free(restored);
        }
    } else if (err[0] != '\0') {
        printf("       decoder said: %s\n", err);
    }

    report(name, ok);
    free_compress_result(&cr);
    free_decompress_result(&dr);
}

/* Writes the given bytes as a .huff file and checks that the decoder
   REJECTS it with an error message. */
static void expect_fail(const char *name, const uint8_t *data, size_t size)
{
    static DecompressResult dr;
    char err[256] = "";

    write_file(HUFF_FILE, data, size);
    int result = decompress_file(HUFF_FILE, OUT_FILE, &dr, err, sizeof(err));
    free_decompress_result(&dr);

    report(name, result != 0 && err[0] != '\0');
    if (result != 0) {
        printf("       (error was: %s)\n", err);
    }
}

/* Round-trip tests for normal and edge-case inputs. */
static void run_round_trip_tests(void)
{
    const char *text = "hello world\nthis is a test\twith tabs\r\nand CRLF lines\n";

    round_trip("empty file", (const uint8_t *)"", 0);
    round_trip("single byte \"a\"", (const uint8_t *)"a", 1);
    round_trip("one symbol repeated \"aaaa\"", (const uint8_t *)"aaaa", 4);
    round_trip("two symbols \"ab\"", (const uint8_t *)"ab", 2);
    round_trip("text with newlines and tabs", (const uint8_t *)text, strlen(text));

    /* Every byte value 0..255 once: all leaves have equal frequency (ties). */
    uint8_t all_bytes[256];
    for (int i = 0; i < 256; i++) {
        all_bytes[i] = (uint8_t)i;
    }
    round_trip("all 256 byte values", all_bytes, sizeof(all_bytes));

    /* Very skewed frequencies (Fibonacci-like) give long codes. */
    size_t skew_size = 0;
    uint8_t *skewed = malloc(100000);
    if (skewed != NULL) {
        size_t count = 1, prev = 1;
        for (int sym = 0; sym < 20 && skew_size < 100000; sym++) {
            for (size_t j = 0; j < count && skew_size < 100000; j++) {
                skewed[skew_size++] = (uint8_t)('A' + sym);
            }
            size_t next = count + prev;
            prev = count;
            count = next;
        }
        round_trip("skewed frequencies (long codes)", skewed, skew_size);
        free(skewed);
    }

    /* 1 MB of pseudo-random bytes (same every run because of srand(42)). */
    size_t big_size = 1024 * 1024;
    uint8_t *big = malloc(big_size);
    if (big != NULL) {
        srand(42);
        for (size_t i = 0; i < big_size; i++) {
            big[i] = (uint8_t)(rand() % 256);
        }
        round_trip("1 MB random bytes", big, big_size);
        free(big);
    }
}

/* Failure tests: corrupt or fake .huff files. */
static void run_failure_tests(void)
{
    /* Wrong magic bytes. */
    const uint8_t bad_magic[] = { 'A', 'B', 'C', 'D', 1, 0, 0, 0, 1, 0, 'a', 1, 0, 0, 0 };
    expect_fail("bad magic bytes", bad_magic, sizeof(bad_magic));

    /* Shorter than the 10-byte header. */
    const uint8_t too_short[] = { 'H', 'U', 'F', 'F', 5 };
    expect_fail("file shorter than header", too_short, sizeof(too_short));

    /* k = 300 (0x012C) is more than 256 possible symbols. */
    const uint8_t too_many[] = { 'H', 'U', 'F', 'F', 0, 0, 0, 0, 0x2C, 0x01 };
    expect_fail("symbol count > 256", too_many, sizeof(too_many));

    /* Says k = 2 but has only one table entry. */
    const uint8_t cut_table[] = { 'H', 'U', 'F', 'F', 2, 0, 0, 0, 2, 0, 'a', 1, 0, 0, 0 };
    expect_fail("truncated frequency table", cut_table, sizeof(cut_table));

    /* Counts (1 + 1 = 2) do not match the original size (5). */
    const uint8_t bad_total[] = { 'H', 'U', 'F', 'F', 5, 0, 0, 0, 2, 0,
                                  'a', 1, 0, 0, 0,  'b', 1, 0, 0, 0 };
    expect_fail("frequencies do not add up to size", bad_total, sizeof(bad_total));

    /* Valid header for "ab" (2 bytes) but the packed bits are missing. */
    const uint8_t no_bits[] = { 'H', 'U', 'F', 'F', 2, 0, 0, 0, 2, 0,
                                'a', 1, 0, 0, 0,  'b', 1, 0, 0, 0 };
    expect_fail("compressed bits missing", no_bits, sizeof(no_bits));
}

int main(void)
{
    printf("=== Round-trip tests ===\n");
    run_round_trip_tests();

    printf("\n=== Corrupt file tests ===\n");
    run_failure_tests();

    remove(IN_FILE);
    remove(HUFF_FILE);
    remove(OUT_FILE);

    printf("\n%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
