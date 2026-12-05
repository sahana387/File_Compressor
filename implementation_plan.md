# Huffman File Compressor & Decompressor — Two-Person Implementation Plan (100% Pure C Backend + Plain HTML/CSS/JS Frontend)

A **Data Structures & Algorithms (DSA)** course project whose **entire backend—including the HTTP server, compression, decompression, and all data structures—is written in C (C11)**, paired with a **plain HTML, CSS, and Vanilla JavaScript** frontend (no Python, no Node, no React, no external libraries).

It compresses `.txt` files into a compact binary `.huff` format, decompresses `.huff` files back to the exact original `.txt`, displays size-reduction & Shannon entropy metrics, and visualizes the Huffman tree and Min-Heap merges step by step.

Both contributors share **equal C systems/DSA programming and frontend/visualization responsibilities**.

---

## 1. Tech Stack & Architecture (Zero Python, Zero Frameworks)

- **Backend & Built-in HTTP Server**: **100% Pure C (C11)** compiled with `gcc` / `Makefile`.
  - Uses standard C headers (`<stdio.h>`, `<stdlib.h>`, `<stdint.h>`, `<string.h>`, `<math.h>`) plus thin `#ifdef _WIN32` Winsock2 (`-lws2_32`) / POSIX (`<sys/socket.h>`) socket wrapper in `http_server.c`—zero third-party libraries required.
  - Compiles into a single executable (`build/huff.exe` on Windows, `build/huff` on Linux/macOS) supporting **both** Web Server mode (`./build/huff` → `http://localhost:8080`) and direct CLI mode (`./build/huff compress ...`, `./build/huff decompress ...`).
- **Frontend**: Plain `public/index.html` + `public/styles.css` + modular Vanilla JavaScript (`type="module"`), generating inline **SVG** diagrams (`document.createElementNS`).
- **Clean Binary HTTP Transfer (No `multipart/form-data` complexity in C)**:
  - The browser sends the uploaded file's raw `ArrayBuffer` directly as the `POST` body (`Content-Type: application/octet-stream`, filename in query param `?name=...`).
  - The C server reads `Content-Length` bytes, runs compression/decompression, and responds with a single JSON payload containing all visualization data **plus** the Base64-encoded `.huff` (or restored `.txt`) file for instant browser download.

### High-Level Data Flow

```mermaid
flowchart LR
    subgraph Frontend["Plain HTML / CSS / Vanilla JS (public/)"]
        U1["Upload .txt (raw ArrayBuffer)"] --> API1["POST /api/compress?name=..."]
        U2["Upload .huff (raw ArrayBuffer)"] --> API2["POST /api/decompress?name=..."]
        VIZ["Metrics, Freq Table, SVG Tree, Step Playback, Bit Preview"]
        DL1["Download .huff (from Base64)"]
        DL2["Download Restored .txt"]
    end

    subgraph CServer["100% Pure C11 Backend & HTTP Server (src/c/)"]
        API1 --> HTTP["http_server.c (Static files + API)"]
        API2 --> HTTP
        HTTP --> PA["Person A: Freq Map -> Min-Heap -> Huffman Tree -> DFS Codes -> BitWriter + Entropy"]
        PA --> JSON1["json_export.c (viz JSON + Base64 .huff)"]
        JSON1 --> VIZ
        JSON1 --> DL1
        HTTP --> PB["Person B: Header Parser -> Rebuild Tree -> BitReader Tree-Walk Decoder"]
        PB --> JSON2["json_export.c (restored text + tree JSON)"]
        JSON2 --> DL2
    end
```

### Project Directory Structure & File Ownership

```text
File_Compressor/
├── Makefile                      # Compiles C backend & tests (gcc -std=c11 -Wall -Wextra -O2)
├── implementation_plan.md
├── README.md
├── src/
│   └── c/                        # 100% PURE C11 BACKEND
│       ├── huffman.h             # SHARED: C structs & function prototypes (Day 1)
│       ├── frequency.c           # PERSON A: O(n) byte frequency counter (uint32_t[256])
│       ├── min_heap.c            # PERSON A: Binary Min-Heap from scratch
│       ├── huffman_tree.c        # PERSON A: Tree builder + merge step recorder + free_tree()
│       ├── code_table.c          # PERSON A: DFS prefix code generator + Shannon entropy
│       ├── encoder.c             # PERSON A: C BitWriter + .huff binary encoder (in-memory/file)
│       ├── decoder.c             # PERSON B: C BitReader + header validator + tree-walk decoder
│       ├── json_export.c         # PERSON B: JSON serializer + Base64 encoder
│       ├── http_server.c         # PERSON B: Pure C HTTP/1.1 server (Winsock2/POSIX) serving public/ & /api/*
│       └── main.c                # PERSON B: Entry point (Web server mode & CLI mode)
├── tests/
│   └── test_huffman.c            # PERSON B: C unit & round-trip test suite (memcmp verification)
└── public/                       # PLAIN HTML / CSS / VANILLA JS FRONTEND
    ├── index.html                # SHARED: Compress & Decompress UI shell (Day 1)
    ├── styles.css                # SHARED: Clean academic theme, grid, tables, SVG styles
    └── js/
        ├── app.js                # SHARED: Tab switching & fetch('/api/*') wiring
        ├── statsView.js          # PERSON A: Size reduction & Shannon entropy dashboard
        ├── freqTableView.js      # PERSON A: Sortable frequency & prefix code table
        ├── bitPreviewView.js     # PERSON A: 8-bit binary vs Huffman code comparison
        ├── treeSvgView.js        # PERSON B: Recursive SVG tree layout + DFS path highlight
        ├── stepPlayerView.js     # PERSON B: Min-Heap merge step-playback state machine
        └── decompressView.js     # PERSON B: .huff upload UI & restored .txt download
```

---

## 2. Shared Contracts (Agree Together First — ~1 Hour)

Both teammates finalize `src/c/huffman.h`, the `.huff` binary header, and the JSON API payload on Day 1.

### Binary `.huff` File Format (Shared Encoder & Decoder Spec)

Using a byte-level (`0–255`, `uint8_t`) alphabet in C avoids multi-byte UTF-8 string pitfalls, bounds the Min-Heap to at most **256 leaf nodes**, and keeps memory management deterministic:

| Field | Size | Description |
| :--- | :--- | :--- |
| **Magic Bytes** | 4 bytes | `"HUFF"` (`0x48 0x55 0x46 0x46`) to validate `.huff` files |
| **Original File Size** | 4 bytes (`uint32_t`, LE) | Exact byte count so trailing padding bits in the last byte are ignored |
| **Unique Symbol Count ($k$)** | 2 bytes (`uint16_t`, LE) | Number of distinct byte values (`1–256`) |
| **Frequency Table** | $k \times 5$ bytes | Per entry: byte value (`uint8_t`, 1 byte) + count (`uint32_t`, 4 bytes) |
| **Packed Bitstream** | $\lceil \text{totalBits} / 8 \rceil$ bytes | Huffman bits packed MSB-first into bytes |

> [!NOTE]
> **Small-file overhead note:** On very small `.txt` files (under ~100 bytes), storing the header can make `.huff` slightly larger than the original `.txt`. Showing **both** *Total `.huff` Size (with header)* and *Encoded Payload Size (bits only)* makes this transparent to evaluators.

### JSON API Response Schema (Returned by C `http_server.c` to Vanilla JS)

**`POST /api/compress?name=sample.txt`** (Request body: raw `.txt` bytes):

```json
{
  "fileName": "sample.txt",
  "originalSizeBytes": 1024,
  "compressedPayloadBytes": 512,
  "compressedTotalBytes": 560,
  "reductionPercent": 45.31,
  "avgBitsPerSymbol": 4.0,
  "shannonEntropy": 3.88,
  "codingEfficiencyPercent": 97.0,
  "compressedBase64": "SFVGRg...",
  "frequencies": [
    { "byte": 101, "label": "e", "count": 120, "probability": 0.117, "code": "10", "bitsSaved": 720 }
  ],
  "treeRoot": {
    "id": 12,
    "symbol": -1,
    "label": "1024",
    "freq": 1024,
    "left": { "...": "..." },
    "right": { "...": "..." }
  },
  "buildSteps": [
    {
      "stepIndex": 1,
      "left": { "id": 1, "label": "z", "freq": 2 },
      "right": { "id": 2, "label": "q", "freq": 3 },
      "merged": { "id": 257, "label": "5", "freq": 5 },
      "heapSnapshot": [ { "id": 257, "label": "5", "freq": 5 } ]
    }
  ],
  "preview": [
    { "byte": 104, "label": "h", "asciiBits": "01101000", "huffmanBits": "101" }
  ]
}
```

**`POST /api/decompress?name=sample.txt.huff`** (Request body: raw `.huff` bytes):

```json
{
  "restoredFileName": "sample.txt",
  "compressedSizeBytes": 560,
  "restoredSizeBytes": 1024,
  "restoredBase64": "aGVsbG8uLi4=",
  "treeRoot": { "...": "..." },
  "frequencies": [ "..." ]
}
```

---

## 3. Balanced Work Split Across Two People

### Person A — C Compression Engine, BitWriter & Metrics Views

**C Programming & DSA (`src/c/`):**
1. **Frequency Counter (`frequency.c`)**: Count byte frequencies in $O(n)$ into `uint32_t freq[256]`, collect active symbols sorted deterministically by `(freq ASC, byte ASC)`.
2. **Custom Binary Min-Heap (`min_heap.c`)**: Array-backed min-heap of `HuffmanNode*` (`heap_push`, `heap_pop`, `sift_up`, `sift_down`) with deterministic tie-breaking `(freq, min_symbol)` so encoder and decoder build identical trees.
3. **Huffman Tree Builder & Step Logger (`huffman_tree.c`)**:
   - Greedy $O(k \log k)$ tree construction recording `MergeStep` snapshots for visualization.
   - Export `build_huffman_tree()` and `free_huffman_tree()` so Person B's decoder can reuse them cleanly with zero memory leaks.
   - Handle edge cases: empty input (`0` bytes) and single-unique-byte files (assign 1-bit code `"0"`).
4. **DFS Prefix Code Table & Shannon Entropy (`code_table.c`)**:
   - Recursive DFS (`left = '0'`, `right = '1'`) populating `char codes[256][257]`.
   - Compute Shannon Entropy $H = -\sum p_i \log_2(p_i)$ and coding efficiency $(H / \bar{L}) \times 100\%$.
5. **C BitWriter & `.huff` Encoder (`encoder.c`)**:
   - Bit accumulator (`uint8_t current_byte`, `int bit_count`) using `<<` and `|` to pack Huffman bits MSB-first into a dynamically grown byte buffer (plus helper to write to `FILE*` in CLI mode).
   - Write the `"HUFF"` binary header and return compression metrics.

**Plain HTML/JS UI (`public/js/`):**
6. **`statsView.js`**: Render Original Size, Compressed `.huff` Size, Payload Size, % Size Reduction bar, Avg Bits/Byte, and Shannon Entropy efficiency.
7. **`freqTableView.js`**: Render sortable table of byte/character labels (`Space`, `\n`, `\t`), counts, probabilities, Huffman codes, and bit savings; clicking a row triggers Person B's SVG path highlight.
8. **`bitPreviewView.js`**: Render the first ~32 bytes showing 8-bit binary vs. Huffman bits side by side.

---

### Person B — C Decompression Engine, C HTTP Server, Tree Layout & Playback Visualizer

**C Programming & Systems (`src/c/`, `tests/`):**
1. **C BitReader & Binary `.huff` Decoder (`decoder.c`)**:
   - Implement `BitReader` (`read_bit()` extracting MSB-first bits from a byte buffer using `>>` and `&`).
   - Parse and validate `.huff` headers (verify `"HUFF"` magic bytes, validate `unique_count` and `original_size`, reject truncated/corrupt payloads cleanly with HTTP `400` / error code).
   - Reconstruct the identical Huffman tree using `build_huffman_tree()`, then traverse bit-by-bit (`0` → left, `1` → right) for `original_size` bytes (handling single-node trees cleanly!).
2. **C JSON Exporter & Base64 Encoder (`json_export.c`)**:
   - Serialize `HuffmanNode*` recursively, `MergeStep[]` snapshots, prefix codes, stats, and Base64-encoded binary output into a dynamic C string buffer (properly escaping JSON strings).
3. **Pure C HTTP/1.1 Server (`http_server.c`)**:
   - Cross-platform C socket server (`<winsock2.h>` on Windows / `<sys/socket.h>` on Linux/macOS).
   - Serves static files from `public/` safely (with MIME types for `.html`, `.css`, `.js` and `..` path-traversal checks).
   - Parses `POST /api/compress` and `POST /api/decompress` `Content-Length` bodies and invokes `compress_buffer()` / `decompress_buffer()` directly in C—zero external processes or temp files needed!
4. **C Entry Point & Build (`main.c`, `Makefile`)**:
   - Runs HTTP server on `http://localhost:8080` by default, or CLI mode (`compress <in> <out>`, `decompress <in> <out>`).
5. **C Round-Trip & Edge-Case Test Suite (`tests/test_huffman.c`)**:
   - Automated C tests checking `decompress(compress(x)) == x` via `memcmp` for empty input, single-byte files (`"aaaa"`), newlines/tabs, binary/UTF-8 bytes, corrupt `.huff` headers, and large `.txt` files (100 KB+ / 1 MB+).

**Plain HTML/JS Visualizer (`public/js/`):**
6. **`treeSvgView.js`**: Implement a **recursive in-order + depth-level binary tree layout algorithm** computing non-overlapping `(x, y)` SVG coordinates for up to 256-leaf trees, with `0`/`1` edge labels, zoom/pan controls, and **DFS root-to-leaf path highlighting**.
7. **`stepPlayerView.js`**: Build the Min-Heap merge **step-playback state machine** (`Reset`, `Prev`, `Play/Pause`, `Next`, scrubber) animating `buildSteps[]` returned by C.
8. **`decompressView.js`**: `.huff` upload UI, error banner for corrupt files, restored text preview, reconstructed SVG tree view, and **"Download Restored (.txt)"** (decoding `restoredBase64` into a `Blob`).

---

## 4. Phased Timeline & Git Workflow

| Phase | Joint (Day 1) | Person A | Person B |
| :--- | :--- | :--- | :--- |
| **Phase 1: Contract & Skeleton** | `src/c/huffman.h`, `Makefile`, `public/index.html`, `public/styles.css` | `frequency.c`, `min_heap.c` | `json_export.c`, `http_server.c` (static file serving), `main.c` |
| **Phase 2: Core C Algorithms** | Verify `gcc` compiles cleanly (`-Wall -Wextra`) | `huffman_tree.c`, `code_table.c`, `encoder.c` | `decoder.c` (`BitReader` + header parser + tree decoder) + `/api/*` routes |
| **Phase 3: Web UI & Visualizer** | Wire `public/js/app.js` | `statsView.js`, `freqTableView.js`, `bitPreviewView.js` | `treeSvgView.js`, `stepPlayerView.js`, `decompressView.js` |
| **Phase 4: Testing & Polish** | End-to-end demo & viva prep | Fix compression edge cases / entropy accuracy | `tests/test_huffman.c` round-trip & large-file suite |

### Git Workflow (Zero Merge Conflicts)
- Day 1: Agree on `src/c/huffman.h`, `public/index.html`, and `public/styles.css` on `main`.
- Parallel work: Person A (`feat/c-encoder-metrics`) and Person B (`feat/c-decoder-visualizer`) own completely separate `.c` and `.js` files.

---

## 5. Future Extension: Adding `.pdf` Support Later

Because the C backend already operates on **raw bytes (`0–255`)**:
- **Raw `.huff` mode for any file**: Only the frontend `<input accept=".txt">` filter needs to be relaxed to allow `.pdf`—the entire C Min-Heap, Huffman tree, BitWriter, BitReader, and HTTP server already support arbitrary binary bytes!
- **Direct `.pdf` output**: Requires PDF container parsing, `FlateDecode` stream re-compression, and image downsampling (a separate container-level pipeline).
