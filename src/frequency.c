/*
 * frequency.c (Person A)
 *
 * Counts how often each possible byte occurs in the input.
 * A direct-addressed histogram gives O(n) time and O(1) extra space.
 */
#include <string.h>
#include "huffman.h"

void count_frequencies(const uint8_t *data, size_t n,
                       uint32_t freq[MAX_SYMBOLS])
{
    if (freq == NULL) {
        return;
    }

    memset(freq, 0, MAX_SYMBOLS * sizeof(freq[0]));
    if (data == NULL) {
        return;
    }

    for (size_t i = 0; i < n; ++i) {
        /* The input is uint8_t, so all indexes are in the range 0..255. */
        if (freq[data[i]] != UINT32_MAX) {
            ++freq[data[i]];
        }
    }
}
