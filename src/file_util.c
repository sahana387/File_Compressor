/*
 * file_util.c  (Person B)
 *
 * Two small helpers used by the encoder, the decoder and the tests:
 *   read_file  - load a whole file into memory (malloc'd buffer)
 *   write_file - save a buffer to a file
 * Files are opened in BINARY mode ("rb" / "wb") so Windows never changes
 * '\n' into "\r\n" and every byte is kept exactly.
 */
#include <stdlib.h>
#include "huffman.h"

/* Reads the whole file at `path` into a new malloc'd buffer.
   Stores the number of bytes in *size. Returns NULL on any error.
   The caller must free() the returned buffer. */
uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return NULL;
    }

    /* Find the file size: jump to the end, ask the position, jump back. */
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    long length = ftell(f);
    if (length < 0) {
        fclose(f);
        return NULL;
    }
    rewind(f);

    /* malloc(0) is allowed to return NULL, so always ask for at least 1 byte. */
    uint8_t *buffer = malloc(length > 0 ? (size_t)length : 1);
    if (buffer == NULL) {
        fclose(f);
        return NULL;
    }

    size_t got = fread(buffer, 1, (size_t)length, f);
    fclose(f);
    if (got != (size_t)length) {          /* could not read everything */
        free(buffer);
        return NULL;
    }

    *size = (size_t)length;
    return buffer;
}

/* Writes `size` bytes from `data` into the file at `path`
   (creating or overwriting it). Returns 0 on success, -1 on error. */
int write_file(const char *path, const uint8_t *data, size_t size)
{
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        return -1;
    }

    if (size > 0 && fwrite(data, 1, size, f) != size) {
        fclose(f);
        return -1;
    }

    /* fclose can also fail (e.g. disk full while flushing). */
    if (fclose(f) != 0) {
        return -1;
    }
    return 0;
}
