/*
 * code_table.c (Person A)
 *
 * Generates prefix codes with a recursive depth-first traversal.
 * Left edges append '0'; right edges append '1'.
 */
#include <math.h>
#include <string.h>
#include "huffman.h"

static void generate_codes(const HuffmanNode *node,
                           char codes[MAX_SYMBOLS][MAX_CODE_LEN],
                           char path[MAX_CODE_LEN],
                           size_t depth)
{
    if (node == NULL || depth >= MAX_CODE_LEN) {
        return;
    }

    if (node->symbol >= 0 && node->symbol < MAX_SYMBOLS) {
        path[depth] = '\0';
        if (depth == 0) {
            /* A one-symbol alphabet still receives a real one-bit code. */
            codes[node->symbol][0] = '0';
            codes[node->symbol][1] = '\0';
        } else {
            memcpy(codes[node->symbol], path, depth + 1);
        }
        return;
    }

    if (node->left != NULL) {
        path[depth] = '0';
        generate_codes(node->left, codes, path, depth + 1);
    }
    if (node->right != NULL) {
        path[depth] = '1';
        generate_codes(node->right, codes, path, depth + 1);
    }
}

void build_code_table(const HuffmanNode *root,
                      char codes[MAX_SYMBOLS][MAX_CODE_LEN])
{
    char path[MAX_CODE_LEN];

    if (codes == NULL) {
        return;
    }
    memset(codes, 0, MAX_SYMBOLS * MAX_CODE_LEN * sizeof(char));
    if (root == NULL) {
        return;
    }

    generate_codes(root, codes, path, 0);
}

double shannon_entropy(const uint32_t freq[MAX_SYMBOLS], size_t total)
{
    double entropy = 0.0;

    if (freq == NULL || total == 0) {
        return 0.0;
    }

    for (int symbol = 0; symbol < MAX_SYMBOLS; ++symbol) {
        if (freq[symbol] != 0) {
            double probability = (double)freq[symbol] / (double)total;
            entropy -= probability * log2(probability);
        }
    }
    return entropy;
}

double average_code_length(const uint32_t freq[MAX_SYMBOLS],
                           char codes[MAX_SYMBOLS][MAX_CODE_LEN],
                           size_t total)
{
    double average = 0.0;

    if (freq == NULL || codes == NULL || total == 0) {
        return 0.0;
    }

    for (int symbol = 0; symbol < MAX_SYMBOLS; ++symbol) {
        if (freq[symbol] != 0) {
            double probability = (double)freq[symbol] / (double)total;
            average += probability * (double)strlen(codes[symbol]);
        }
    }
    return average;
}
