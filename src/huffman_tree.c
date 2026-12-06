/*
 * huffman_tree.c (Person A)
 *
 * Builds the Huffman tree by repeatedly merging the two minimum nodes.
 * Node ids are deterministic: leaves receive ids in byte order, followed
 * by internal nodes in the order they are created.
 */
#include <stdlib.h>
#include "huffman.h"

HuffmanNode *new_node(uint32_t freq, int symbol, int id,
                      HuffmanNode *left, HuffmanNode *right)
{
    HuffmanNode *node = malloc(sizeof(*node));
    if (node == NULL) {
        return NULL;
    }

    node->freq = freq;
    node->symbol = symbol;
    node->id = id;
    node->left = left;
    node->right = right;
    return node;
}

void free_huffman_tree(HuffmanNode *root)
{
    if (root == NULL) {
        return;
    }

    free_huffman_tree(root->left);
    free_huffman_tree(root->right);
    free(root);
}

HuffmanNode *build_huffman_tree(const uint32_t freq[MAX_SYMBOLS],
                                MergeStep **steps, int *step_count)
{
    int unique_count = 0;
    int next_id = 0;
    int recorded_steps = 0;
    MinHeap *heap = NULL;
    MergeStep *merge_steps = NULL;

    if (steps != NULL) {
        *steps = NULL;
    }
    if (step_count != NULL) {
        *step_count = 0;
    }
    if (freq == NULL) {
        return NULL;
    }

    for (int symbol = 0; symbol < MAX_SYMBOLS; ++symbol) {
        if (freq[symbol] != 0) {
            ++unique_count;
        }
    }
    if (unique_count == 0) {
        return NULL;
    }

    if (steps != NULL && step_count != NULL && unique_count > 1) {
        merge_steps = calloc((size_t)(unique_count - 1), sizeof(*merge_steps));
        if (merge_steps == NULL) {
            return NULL;
        }
    }

    heap = heap_create(unique_count);
    if (heap == NULL) {
        free(merge_steps);
        return NULL;
    }

    /* Leaves are inserted in ascending byte order, defining their ids. */
    for (int symbol = 0; symbol < MAX_SYMBOLS; ++symbol) {
        if (freq[symbol] != 0) {
            HuffmanNode *leaf = new_node(freq[symbol], symbol, next_id++, NULL, NULL);
            if (leaf == NULL) {
                for (int i = 0; i < heap->size; ++i) {
                    free_huffman_tree(heap->items[i]);
                }
                heap_free(heap);
                free(merge_steps);
                return NULL;
            }
            heap_push(heap, leaf);
        }
    }

    while (heap->size > 1) {
        HuffmanNode *left = heap_pop(heap);
        HuffmanNode *right = heap_pop(heap);
        uint64_t combined = (uint64_t)left->freq + (uint64_t)right->freq;
        HuffmanNode *parent;

        if (combined > UINT32_MAX) {
            free_huffman_tree(left);
            free_huffman_tree(right);
            for (int i = 0; i < heap->size; ++i) {
                free_huffman_tree(heap->items[i]);
            }
            heap_free(heap);
            free(merge_steps);
            return NULL;
        }

        parent = new_node((uint32_t)combined, -1, next_id++, left, right);
        if (parent == NULL) {
            free_huffman_tree(left);
            free_huffman_tree(right);
            for (int i = 0; i < heap->size; ++i) {
                free_huffman_tree(heap->items[i]);
            }
            heap_free(heap);
            free(merge_steps);
            return NULL;
        }

        heap_push(heap, parent);

        if (merge_steps != NULL) {
            MergeStep *step = &merge_steps[recorded_steps++];
            step->left = left;
            step->right = right;
            step->merged = parent;
            step->heap_size = heap->size;
            for (int i = 0; i < heap->size; ++i) {
                step->heap_ids[i] = heap->items[i]->id;
            }
        }
    }

    HuffmanNode *root = heap_pop(heap);
    heap_free(heap);

    if (steps != NULL && step_count != NULL) {
        *steps = merge_steps;
        *step_count = recorded_steps;
    } else {
        free(merge_steps);
    }

    return root;
}
