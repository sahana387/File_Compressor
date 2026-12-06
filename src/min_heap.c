/*
 * min_heap.c (Person A)
 *
 * Array-backed binary min-heap of HuffmanNode pointers.
 * Priority: lower frequency first; ties: lower node id first.
 */
#include <stdlib.h>
#include "huffman.h"

static int node_less(const HuffmanNode *a, const HuffmanNode *b)
{
    if (a->freq != b->freq) {
        return a->freq < b->freq;
    }
    return a->id < b->id;
}

static void swap_nodes(HuffmanNode **a, HuffmanNode **b)
{
    HuffmanNode *temporary = *a;
    *a = *b;
    *b = temporary;
}

static void sift_up(MinHeap *heap, int index)
{
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (!node_less(heap->items[index], heap->items[parent])) {
            break;
        }
        swap_nodes(&heap->items[index], &heap->items[parent]);
        index = parent;
    }
}

static void sift_down(MinHeap *heap, int index)
{
    for (;;) {
        int left = 2 * index + 1;
        int right = left + 1;
        int smallest = index;

        if (left < heap->size &&
            node_less(heap->items[left], heap->items[smallest])) {
            smallest = left;
        }
        if (right < heap->size &&
            node_less(heap->items[right], heap->items[smallest])) {
            smallest = right;
        }
        if (smallest == index) {
            break;
        }

        swap_nodes(&heap->items[index], &heap->items[smallest]);
        index = smallest;
    }
}

MinHeap *heap_create(int capacity)
{
    MinHeap *heap;
    int actual_capacity = capacity > 0 ? capacity : 1;

    heap = malloc(sizeof(*heap));
    if (heap == NULL) {
        return NULL;
    }

    heap->items = malloc((size_t)actual_capacity * sizeof(heap->items[0]));
    if (heap->items == NULL) {
        free(heap);
        return NULL;
    }

    heap->size = 0;
    heap->capacity = actual_capacity;
    return heap;
}

void heap_push(MinHeap *heap, HuffmanNode *node)
{
    if (heap == NULL || node == NULL) {
        return;
    }

    if (heap->size == heap->capacity) {
        int new_capacity = heap->capacity > 0 ? heap->capacity * 2 : 1;
        HuffmanNode **new_items;

        if (new_capacity < heap->capacity) {
            return; /* integer overflow */
        }
        new_items = realloc(heap->items,
                            (size_t)new_capacity * sizeof(heap->items[0]));
        if (new_items == NULL) {
            return;
        }
        heap->items = new_items;
        heap->capacity = new_capacity;
    }

    heap->items[heap->size] = node;
    sift_up(heap, heap->size);
    ++heap->size;
}

HuffmanNode *heap_pop(MinHeap *heap)
{
    HuffmanNode *minimum;

    if (heap == NULL || heap->size == 0) {
        return NULL;
    }

    minimum = heap->items[0];
    --heap->size;

    if (heap->size > 0) {
        heap->items[0] = heap->items[heap->size];
        sift_down(heap, 0);
    }
    return minimum;
}

void heap_free(MinHeap *heap)
{
    if (heap != NULL) {
        free(heap->items);
        free(heap);
    }
}
