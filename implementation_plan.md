# Huffman File Compressor & Decompressor — Two-Person Implementation Plan

A **DSA course project**. **All compression/decompression logic and data structures are in C (C11)**. A **plain HTML + CSS + JavaScript** page lets you upload files, download results, and see the algorithm step by step.

**Design goal: every line must be explainable in the viva.** So:

- **C does all the DSA work** and is a normal command-line program (`huff.exe compress ...` / `huff.exe decompress ...`).
- **A tiny Python server (`server.py`, standard library only, ~50 lines)** connects the browser to the C program. It just saves the upload to a file, runs `huff.exe`, and sends back the JSON. **No compression logic in Python.** This replaces writing a socket server in C, which is long and hard to explain.
- **No Base64, no JSON escaping in C.** Output files are downloaded by URL, and C prints only numbers and `"0101"` strings into JSON. JS turns byte numbers into characters.
- **No frameworks, no npm, no pip packages.** Plain `<script>` tags in the frontend.
- **`malloc` / `free` are used** for tree nodes, the heap array, file buffers and the merge-step list, and everything is freed at the end.

---

## 1. Features (all kept)

| # | Feature | Where |
| :--- | :--- | :--- |
| 1 | Upload `.txt` in the browser → download real binary `.huff` | `server.py` + C encoder |
| 2 | Upload `.huff` → download the exact original `.txt` | `server.py` + C decoder |
| 3 | Works from the command line too (no browser needed) | `main.c` |
| 4 | Stats: original size, total `.huff` size, payload-only size, % reduction, compression ratio, avg bits/byte vs 8, Shannon entropy, coding efficiency % | C computes, `statsView.js` shows |
| 5 | Frequency & code table: byte, label (`Space`, `\n`, `\t`), count, probability, code, code length, bits saved; **sortable**; click a row → highlight its path in the tree | `freqTableView.js` |
| 6 | Huffman tree as SVG, `0`/`1` edge labels, **zoom & pan**, **root-to-leaf path highlight** | `treeSvgView.js` |
| 7 | Step-by-step heap merge playback: **Reset, Prev, Play/Pause, Next, scrubber**, shows heap contents after each merge | `stepPlayerView.js` |
| 8 | Bit preview: first 32 characters, 8-bit ASCII vs Huffman bits side by side | `bitPreviewView.js` |
| 9 | Decompress view: restored text preview, rebuilt tree, sizes, error banner for corrupt files | `decompressView.js` |
| 10 | Edge cases: empty file, single repeated byte, ties, corrupt/truncated `.huff` → clear error (HTTP 400 / exit code 1) | C + `server.py` |
| 11 | Automated round-trip tests in C | `tests/test_huffman.c` |

---

## 2. How It Works

```text
 Browser (public/)                 server.py (Python)                    huff.exe (C)
 ─────────────────                 ──────────────────                    ────────────
 pick sample.txt ── POST /api/compress ──► save body to work/input.txt
                                          run: huff compress work/input.txt
                                               work/output.huff work/report.json ──► does ALL the Huffman work
                                          read work/report.json ◄─────────────────── writes .huff + report.json
 draw stats/table/tree/steps ◄── JSON ────┘
 "Download .huff" = link to /work/output.huff  (served as a normal file)

 pick sample.huff ─ POST /api/decompress ─► save to work/input.huff
                                          run: huff decompress work/input.huff
                                               work/restored.txt work/report.json ──► rebuilds tree, decodes bits
 draw restored view ◄── JSON ─────────────┘   (if huff exits with 1 → server returns 400 + error text)
 "Download .txt" = link to /work/restored.txt
```

The browser sends the file's raw bytes as the POST body (`fetch(url, { method: "POST", body: file })`), so there is no form/multipart parsing.

---

## 3. Project Structure & Ownership

```text
File_Compressor/
├── Makefile                  # SHARED  make / make test / make clean
├── README.md
├── implementation_plan.md
├── samples/sample.txt        # SHARED  demo input
├── src/                      # ── C (all the DSA logic) ──
│   ├── huffman.h             # SHARED  structs + prototypes (the contract)
│   ├── frequency.c           # A  count each byte's frequency
│   ├── min_heap.c            # A  binary min-heap of HuffmanNode* (malloc'd array)
│   ├── huffman_tree.c        # A  build tree (malloc nodes), record merge steps, free tree
│   ├── code_table.c          # A  DFS codes + entropy + avg code length
│   ├── encoder.c             # A  BitWriter + .huff writer + fills CompressResult
│   ├── decoder.c             # B  BitReader + header check + tree-walk decoder
│   ├── json_export.c         # B  write compress / decompress report.json with fprintf
│   ├── file_util.c           # B  read whole file into malloc'd buffer, write buffer to file
│   └── main.c                # B  command-line entry: compress / decompress
├── server/
│   └── server.py             # B  tiny bridge: serves public/, runs huff.exe for /api/*
├── tests/
│   └── test_huffman.c        # B  round-trip + edge-case tests
├── work/                     # (created at runtime, in .gitignore) temp uploads & outputs
└── public/                   # ── Frontend ──
    ├── index.html            # SHARED  Compress / Decompress tabs, <script> tags
    ├── styles.css            # SHARED
    └── js/
        ├── app.js            # SHARED  tab switching, upload → fetch → call views
        ├── labels.js         # SHARED  byteLabel(b): 32→"Space", 10→"\n", 9→"\t"
        ├── statsView.js      # A
        ├── freqTableView.js  # A
        ├── bitPreviewView.js # A
        ├── treeSvgView.js    # B
        ├── stepPlayerView.js # B
        └── decompressView.js # B
```

---

## 4. Shared Contract: `src/huffman.h`

Write this **together first**. Then each person works only in their own files.

```c
#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

#define MAX_SYMBOLS  256    /* a byte has 256 possible values          */
#define MAX_CODE_LEN 256    /* longest code is 255 bits + '\0'         */
#define PREVIEW_LEN  32     /* how many bytes the bit preview shows    */

/* ---------- Tree ---------- */
typedef struct HuffmanNode {
    uint32_t freq;                  /* count of bytes under this node             */
    int symbol;                     /* 0..255 for a leaf, -1 for internal node    */
    int id;                         /* unique number: leaves 0..k-1, then k, k+1… */
    struct HuffmanNode *left;       /* bit 0 */
    struct HuffmanNode *right;      /* bit 1 */
} HuffmanNode;

HuffmanNode *new_node(uint32_t freq, int symbol, int id,
                      HuffmanNode *left, HuffmanNode *right);   /* malloc */
void free_huffman_tree(HuffmanNode *root);                     /* post-order free */

/* ---------- Min-heap (priority queue) ---------- */
typedef struct {
    HuffmanNode **items;            /* malloc'd array of node pointers */
    int size;
    int capacity;
} MinHeap;

MinHeap     *heap_create(int capacity);
void         heap_push(MinHeap *h, HuffmanNode *node);
HuffmanNode *heap_pop(MinHeap *h);
void         heap_free(MinHeap *h);         /* frees the array, NOT the nodes */

/* ---------- Merge steps (for playback) ---------- */
typedef struct {
    HuffmanNode *left;              /* 1st popped (smallest)      */
    HuffmanNode *right;             /* 2nd popped                 */
    HuffmanNode *merged;            /* new parent pushed back     */
    int heap_ids[MAX_SYMBOLS];      /* ids in the heap after push */
    int heap_size;
} MergeStep;

/* Builds the tree from freq[]. If steps != NULL, *steps gets a malloc'd
   array of merges and *step_count its length (caller frees it).
   Returns root, or NULL if all frequencies are 0 (empty file). */
HuffmanNode *build_huffman_tree(const uint32_t freq[MAX_SYMBOLS],
                                MergeStep **steps, int *step_count);

/* ---------- Frequencies & codes ---------- */
void   count_frequencies(const uint8_t *data, size_t n, uint32_t freq[MAX_SYMBOLS]);
void   build_code_table(const HuffmanNode *root, char codes[MAX_SYMBOLS][MAX_CODE_LEN]);
double shannon_entropy(const uint32_t freq[MAX_SYMBOLS], size_t total);
double average_code_length(const uint32_t freq[MAX_SYMBOLS],
                           char codes[MAX_SYMBOLS][MAX_CODE_LEN], size_t total);

/* ---------- Results passed to json_export.c ---------- */
typedef struct {
    uint32_t freq[MAX_SYMBOLS];
    char codes[MAX_SYMBOLS][MAX_CODE_LEN];
    HuffmanNode *root;
    MergeStep *steps;
    int step_count;
    uint8_t preview[PREVIEW_LEN];   /* first bytes of input, for bit preview */
    int preview_len;
    size_t original_bytes;
    size_t payload_bytes;           /* packed bits only      */
    size_t total_bytes;             /* header + payload      */
    double entropy;
    double avg_bits;
} CompressResult;

typedef struct {
    uint32_t freq[MAX_SYMBOLS];
    char codes[MAX_SYMBOLS][MAX_CODE_LEN];
    HuffmanNode *root;
    size_t compressed_bytes;
    size_t restored_bytes;
} DecompressResult;

/* ---------- Person A ---------- */
int compress_file(const char *in_path, const char *out_path, CompressResult *r);  /* 0 = ok */
void free_compress_result(CompressResult *r);

/* ---------- Person B ---------- */
int decompress_file(const char *in_path, const char *out_path,
                    DecompressResult *r, char *err, size_t err_size);              /* 0 = ok */
void free_decompress_result(DecompressResult *r);

int write_compress_json(const char *path, const char *file_name, const CompressResult *r);
int write_decompress_json(const char *path, const char *file_name, const DecompressResult *r);

uint8_t *read_file(const char *path, size_t *size);            /* malloc'd, caller frees */
int      write_file(const char *path, const uint8_t *data, size_t size);

#endif
```

**Where `malloc` is used (good viva topic):**

| What | Allocated in | Freed in |
| :--- | :--- | :--- |
| Every `HuffmanNode` | `new_node` | `free_huffman_tree` (post-order: children first, then parent) |
| Heap array `items` | `heap_create` | `heap_free` |
| Merge step list | `build_huffman_tree` | `free_compress_result` |
| Whole input file buffer | `read_file` | after encoding/decoding finishes |
| Output byte buffer (grows ×2 with `realloc`) | `BitWriter` in `encoder.c` / decoded output in `decoder.c` | after writing to disk |

---

## 5. `.huff` Binary Format

| Field | Size | Meaning |
| :--- | :--- | :--- |
| Magic | 4 bytes | `'H' 'U' 'F' 'F'` |
| Original size | 4 bytes, little-endian | bytes in original file (decoder stops here, ignores padding bits) |
| Symbol count `k` | 2 bytes, little-endian | distinct byte values, 0–256 |
| Frequency table | `k × 5` bytes | 1 byte symbol + 4 byte count |
| Packed bits | rest | Huffman bits, 8 per byte, first bit in the highest position (MSB) |

- Multi-byte numbers are written byte-by-byte with shifts (`x & 0xFF`, `(x >> 8) & 0xFF`, …), so it's the same on every machine.
- The decoder **rebuilds the same tree** by calling the same `build_huffman_tree()` with the same frequencies. Ties are broken by **smaller `id` first**, and leaves get ids in byte order (0..255), so the tree is always identical.
- Small files (< ~100 bytes) can get **bigger** because of the header. That's why the stats show both *total* and *payload-only* size.

---

## 6. JSON Reports (C → Python → JS)

**Compress (`report.json`):**

```json
{
  "mode": "compress",
  "fileName": "sample.txt",
  "originalBytes": 1024,
  "payloadBytes": 512,
  "totalBytes": 560,
  "reductionPercent": 45.31,
  "compressionRatio": 1.83,
  "avgBits": 4.00,
  "entropy": 3.88,
  "efficiencyPercent": 97.0,
  "symbols": [
    { "byte": 101, "count": 120, "probability": 0.1172, "code": "010", "bitsSaved": 600 }
  ],
  "tree": { "id": 40, "freq": 1024, "symbol": -1,
            "left": { "id": 3, "freq": 120, "symbol": 101, "left": null, "right": null },
            "right": { "...": "..." } },
  "steps": [
    { "left": 1, "right": 2, "merged": 21, "heap": [5, 21, 7] }
  ],
  "preview": [ { "byte": 104, "code": "1011" } ]
}
```

**Decompress (`report.json`):** `mode: "decompress"`, `fileName`, `compressedBytes`, `restoredBytes`, `symbols`, `tree`. The restored text itself is loaded by the browser from `/work/restored.txt`.

- `tree` is printed by a **recursive** function `write_node(FILE*, HuffmanNode*)`: print my fields, then recurse left, then right (`null` if no child).
- `steps[].left/right/merged/heap` are node **ids**. JS finds the freq of each id from the tree.
- `bitsSaved = count × (8 − code length)`. `efficiency = entropy / avgBits × 100`.
- On error, C prints one line to **stderr** (e.g. `Error: not a .huff file (bad magic)`) and exits with code `1`. `server.py` sends that line back with HTTP `400`.

---

## 7. Work Split

### Person A: Compression Engine + Metric Views

| File | Functions | Plain explanation |
| :--- | :--- | :--- |
| `frequency.c` | `count_frequencies` | `for` each byte: `freq[data[i]]++`. O(n) |
| `min_heap.c` | `heap_create`, `heap_push`, `heap_pop`, `heap_free`, `sift_up`, `sift_down`, `node_less` | Array heap: parent `(i-1)/2`, children `2i+1`, `2i+2`. `node_less(a,b)`: smaller freq first; on tie, smaller id. O(log k) per push/pop |
| `huffman_tree.c` | `new_node`, `build_huffman_tree`, `free_huffman_tree` | Make a leaf for each used byte (ids in byte order) → push all → while heap has ≥ 2: pop a, pop b, `new_node(a->freq + b->freq, -1, next_id++, a, b)`, push it, save a `MergeStep` (copy heap ids). Last node is the root. One distinct byte → root is the single leaf |
| `code_table.c` | `build_code_table`, static `dfs`, `shannon_entropy`, `average_code_length` | DFS with a `path` buffer: going left appends `'0'`, going right appends `'1'`, at a leaf `strcpy(codes[symbol], path)`. Single-leaf tree → `"0"`. `H = −Σ p·log2 p`, `avg = Σ p·len` |
| `encoder.c` | `BitWriter`, `bw_init`, `bw_write_bit`, `bw_flush`, `put_u32`, `put_u16`, `compress_file`, `free_compress_result` | `read_file` → count → build tree → codes → write header → for each byte, for each char in its code: `cur = (cur << 1) \| bit; if (++n == 8) emit`. Flush pads the last byte with zeros. Write buffer with `write_file`, fill `CompressResult` |
| `statsView.js` | `renderStats(container, report)` | Cards for all the stats + a % reduction bar |
| `freqTableView.js` | `renderFreqTable(container, report, onRowClick)` | Table rows from `report.symbols`; clicking a header sorts by that column (`array.sort`); clicking a row calls `onRowClick(byte)` → tree highlights the path |
| `bitPreviewView.js` | `renderBitPreview(container, report)` | For each preview item: `byte.toString(2).padStart(8, "0")` vs `code`, then totals (8 × n bits vs Huffman bits) |

### Person B: Decompression Engine, Glue, Tests & Tree/Playback Views

| File | Functions | Plain explanation |
| :--- | :--- | :--- |
| `file_util.c` | `read_file`, `write_file` | `fopen "rb"` → `fseek` to end, `ftell` = size → `rewind` → `malloc(size)` → `fread`. Write: `fopen "wb"` + `fwrite` |
| `decoder.c` | `BitReader`, `br_read_bit` | Holds `data`, `size`, `byte_pos`, `bit_pos`. Bit = `(data[byte_pos] >> (7 - bit_pos)) & 1`; move `bit_pos`, and after 8 move to next byte. Returns `-1` if out of data |
| `decoder.c` | `get_u32`, `get_u16` | `b[0] \| b[1] << 8 \| b[2] << 16 \| b[3] << 24` |
| `decoder.c` | `decompress_file`, `free_decompress_result` | `read_file` → check size ≥ 10 and magic `"HUFF"` → read original size, `k` (must be ≤ 256), check `10 + 5k` bytes exist → fill `freq[]` → `build_huffman_tree(freq, NULL, NULL)` → `malloc(original_size)` output → loop `original_size` times: `node = root; while (node is not leaf) { bit = br_read_bit(); if (bit < 0) error "truncated"; node = bit ? node->right : node->left; } out[i] = node->symbol;` → single-leaf tree: fill with that symbol → `write_file`. Fill `DecompressResult` (also `build_code_table` so the view can show codes) |
| `json_export.c` | `write_compress_json`, `write_decompress_json`, static `write_node`, `write_symbols` | `fopen` + `fprintf`. Recursive `write_node` for the tree. Loops for symbols/steps/preview, printing `,` between items |
| `main.c` | `main`, `print_usage` | `huff compress <in> <out.huff> [report.json]` / `huff decompress <in.huff> <out.txt> [report.json]`. On success: print summary, write report if given, return 0. On error: `fprintf(stderr, ...)`, return 1. Always free results |
| `server/server.py` | `Handler.do_GET`, `Handler.do_POST`, `run_huff` | Extends Python's built-in `SimpleHTTPRequestHandler` (serves files for free). `/` → redirect to `/public/index.html`. POST: read `Content-Length` bytes → save to `work/` → `subprocess.run([HUFF, mode, in, out, report])` → if exit code ≠ 0, send 400 + stderr text; else send `report.json` contents |
| `tests/test_huffman.c` | `round_trip`, `expect_fail`, `main` | Write data to a temp file → `compress_file` → `decompress_file` → `read_file` both → `memcmp`. Cases: empty, `"a"`, `"aaaa"`, `"ab"`, all 256 bytes, `\n\t` text, 1 MB random. `expect_fail`: bad magic, truncated file, `k = 300`. Prints `PASS/FAIL` count |
| `treeSvgView.js` | `renderTree(svg, tree)`, `layoutTree`, `highlightPath(svg, byte)`, `highlightStep(svg, ids, newId)`, `enableZoomPan`, `resetTreeView` | **Layout:** in-order DFS; a leaf gets `x = leafCount++ × 40`; an internal node gets `x = (left.x + right.x) / 2`; `y = depth × 60`. Draw `<line>` + `0/1` label for each edge, then `<circle>` + `<text>`. **Path:** DFS from root to the leaf with that byte, adding class `highlight` along the way. **Zoom/pan:** change the SVG `viewBox` on mouse wheel (scale) and on mouse drag (move) |
| `stepPlayerView.js` | `renderStepPlayer(container, report, svg)`, `showStep(i)`, `startPlayback`, `pausePlayback` | State = `current` step index + `timer`. Buttons change `current` and call `showStep`. Play = `setInterval(next, 800)`, Pause = `clearInterval`. Scrubber = `<input type="range">`. `showStep` shows "a(freq) + b(freq) → new(freq)", the heap list, and calls `highlightStep` (popped nodes yellow, new node orange, not-yet-created nodes faded) |
| `decompressView.js` | `renderDecompress(container, svg, report)` (errors: `showError` in app.js) | Sizes, restored text (fetched from `/work/restored.txt`, first ~2000 chars), tree via `renderTree`, download link. Red banner if the server returned 400 |

### Shared (Day 1, together)

- `huffman.h`, `.huff` format, JSON formats (sections 4–6)
- `Makefile`, `index.html`, `styles.css`, `labels.js`
- `app.js`: tab switching; on upload → `fetch("/api/compress?name=" + encodeURIComponent(file.name), { method: "POST", body: file })` → if `!res.ok` show the error, else `res.json()` and call the views.

---

## 8. Build & Run

```powershell
make                                      # → build/huff.exe
python server/server.py                   # → open http://localhost:8000
```

Command line only (no browser):

```powershell
./build/huff.exe compress samples/sample.txt out.huff report.json
./build/huff.exe decompress out.huff back.txt
fc /b samples\sample.txt back.txt         # "no differences encountered"
make test
```

Without make: `gcc -std=c11 -Wall -Wextra -O2 src/*.c -o build/huff.exe -lm`
Tests: the Makefile compiles `tests/test_huffman.c` with every `src/*.c` file **except `main.c`** (the test file has its own `main`).

**Requirements:** `gcc` (MinGW on Windows) and Python 3 (no extra packages).

---

## 9. Edge Cases

| Case | Behaviour |
| :--- | :--- |
| Empty file | `.huff` = header only (size 0, k 0). Decompress gives an empty file. Tree view shows "empty file" |
| One distinct byte (`"aaaa"`) | Single-leaf tree, code `"0"`, 1 bit per byte. Decoder writes the symbol `size` times |
| Equal frequencies | Tie broken by smaller id → same tree in encoder and decoder |
| Bad magic / truncated / `k > 256` | C error message + exit 1 → server 400 → red banner |
| Tiny file | `.huff` total may be bigger than the original; payload is still smaller. Shown in the stats |
| Non-text bytes / UTF-8 | Works: C treats everything as bytes 0–255 |

---

## 10. Timeline & Git

| Phase | Together | Person A | Person B |
| :--- | :--- | :--- | :--- |
| 1. Contract | `huffman.h`, `Makefile`, `index.html`, `styles.css`, `app.js`, hand-written sample `report.json` | `frequency.c`, `min_heap.c` | `file_util.c`, `main.c`, `server.py` (serves the page, runs `huff`) |
| 2. Core C | Zero warnings with `-Wall -Wextra` | `huffman_tree.c`, `code_table.c`, `encoder.c` | `decoder.c`, `json_export.c` |
| 3. Frontend | Real end-to-end upload works | `statsView.js`, `freqTableView.js`, `bitPreviewView.js` | `treeSvgView.js`, `stepPlayerView.js`, `decompressView.js` |
| 4. Testing | Demo + viva practice | Fix encoder/metric bugs | `test_huffman.c`, edge cases |

Git: shared files go to `main` on day 1. Then A works on `feat/encoder`, B on `feat/decoder`. Each `.c`/`.js` file has one owner, so there are no merge conflicts.

---

## 11. Viva Prep — Person B

- **Why is decoding unambiguous?** Huffman codes are *prefix-free*: every symbol is a leaf, so no code is the start of another. The first leaf reached is the answer.
- **How does the decoder get the tree?** It reads the frequency table and calls the **same** `build_huffman_tree()`. Deterministic tie-breaking (by id) gives the identical tree.
- **`br_read_bit`?** `(byte >> (7 - bit_pos)) & 1` picks bit number `bit_pos` counting from the left (MSB first, same order the encoder wrote).
- **Why store the original size?** The last byte is padded with 0s. Stopping after `original_size` symbols means padding is never decoded.
- **How is memory freed?** `free_huffman_tree` is post-order: free left subtree, free right subtree, then the node (freeing the parent first would lose the child pointers). Buffers from `read_file` and the output buffer are freed after use.
- **Decoding complexity?** O(total bits): each bit moves one level down the tree.
- **Why Python?** Only as a messenger between browser and C. It has no Huffman logic. A C socket server would add ~300 lines of networking code unrelated to DSA. The same `huff.exe` works fully from the command line.
- **Tree layout without overlap?** In-order walk gives each leaf its own x column. Parents sit at the midpoint of their children, and y = depth.
- **Why HTTP 400?** It's the standard "bad request" code. The C program's exit code 1 means the input was invalid.

---

## 12. Future Scope

- Any file type (`.pdf`, images) already works at the C level since it's byte-based; only the upload `accept=".txt"` filter would change.
- Replace `server.py` with a C HTTP server if the course later requires 100% C.
