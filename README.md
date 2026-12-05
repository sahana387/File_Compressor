# Huffman File Compressor & Decompressor

A **Data Structures & Algorithms (DSA)** course project whose **entire backend—including the HTTP server, compression, decompression, and all data structures—is written in C (C11)**, paired with a **plain HTML, CSS, and Vanilla JavaScript** frontend (no Python, no Node, no React, no external libraries).

It compresses `.txt` files into a compact binary `.huff` format using **Huffman Coding**, decompresses `.huff` files back into the exact original `.txt`, reports size-reduction & Shannon entropy metrics, and visualizes the algorithm step by step in the browser.

---

## Features

- **100% Pure C11 Backend & HTTP Server**: All data structures, bitwise I/O, compression/decompression, and the local web server run in a single compiled C executable (`build/huff.exe` / `build/huff`), usable via both browser UI and CLI.
- **`.txt` Compression (`.txt` → `.huff`)**: Upload any `.txt` file (or sample text) and download a genuinely smaller binary `.huff` file.
- **Lossless Decompression (`.huff` → `.txt`)**: Upload any `.huff` file to verify and download the exact byte-for-byte original `.txt` file.
- **Compression & Information-Theory Metrics**:
  - Original size vs. compressed `.huff` size (plus encoded payload-only size)
  - Percentage size reduction and compression ratio
  - Average bits per byte compared against fixed 8-bit encoding and **Shannon Entropy** ($H$)
- **Interactive Algorithm Visualization (Evaluator-Friendly)**:
  - **Frequency & Prefix Code Table**: Displays byte/character labels (`Space`, `\n`, `\t`), frequency counts, probabilities, Huffman codes, and bit savings.
  - **Step-by-Step Heap Merge Playback**: Play, pause, and step through every Binary Min-Heap extraction and node merge.
  - **Interactive SVG Huffman Tree**: Recursive tree layout with `0` (left) and `1` (right) edge labels, zoom/pan, and DFS root-to-leaf path highlighting.
  - **Bitstream Comparison Preview**: Side-by-side comparison of 8-bit binary codes vs. variable-length Huffman codes.

---

## Technical Details

### 1. Core Data Structures & Algorithms (Implemented in C11)

| Stage | Data Structure / Algorithm | Time Complexity |
| :--- | :--- | :--- |
| Frequency Analysis | Direct-addressed byte histogram (`uint32_t freq[256]`) | $O(n)$ |
| Priority Queue | Custom array-backed **Binary Min-Heap** (`heap_push`, `heap_pop`, `sift_up`, `sift_down`) | $O(k \log k)$ |
| Tree Construction | Greedy bottom-up merge of two minimum-frequency `HuffmanNode*` nodes | $O(k \log k)$ |
| Code Generation | Recursive Depth-First Search (DFS) traversal (`0` = left, `1` = right) | $O(k)$ |
| Bit-Level Encoding | MSB-first bit packing via C `BitWriter` (`<<`, `\|`) into byte buffer / `FILE*` | $O(n \cdot \bar{L})$ |
| Bit-Level Decoding | MSB-first `BitReader` (`>>`, `&`) + tree-walk decoding | $O(n \cdot \bar{L})$ |
| Tree Visualization Layout | Recursive in-order leaf spacing + depth coordinates + DFS path highlight (JS/SVG) | $O(k)$ |
| Coding Optimality | Shannon Entropy $H = -\sum p_i \log_2(p_i)$ vs. average Huffman code length $\bar{L}$ | $O(k)$ |

*(Where $n$ = file size in bytes, $k \le 256$ = number of unique byte values, and $\bar{L}$ = average Huffman code length.)*

### 2. Binary `.huff` File Format

To achieve real file size reduction on disk, encoded bits are packed into binary bytes rather than saved as ASCII `'0'` and `'1'` characters. Every `.huff` file includes a compact self-contained header so the C decoder can rebuild the exact tree:

| Field | Size | Description |
| :--- | :--- | :--- |
| **Magic Bytes** | 4 bytes | ASCII `"HUFF"` (`0x48 0x55 0x46 0x46`) for format validation |
| **Original File Size** | 4 bytes (`uint32_t`, LE) | Exact byte count so trailing padding bits in the final byte are ignored |
| **Unique Symbol Count ($k$)** | 2 bytes (`uint16_t`, LE) | Number of distinct byte values (`1–256`) |
| **Frequency Table** | $k \times 5$ bytes | Per entry: byte value (`uint8_t`, 1 byte) + frequency (`uint32_t`, 4 bytes) |
| **Packed Bitstream** | $\lceil \text{totalBits} / 8 \rceil$ bytes | Huffman-encoded bits packed MSB-first into bytes |

### 3. Deterministic Tree Construction & Edge Cases

- **Deterministic Tie-Breaking**: Equal-frequency nodes are ordered consistently by `(freq, min_symbol)` so `encoder.c` and `decoder.c` always rebuild the identical tree.
- **Single-Byte-Value Files**: Inputs containing only one unique byte (e.g., `"aaaa"`) are explicitly assigned the 1-bit code `"0"` and handled without infinite loops during decoding.
- **Empty & Corrupt Files**: Empty inputs (`0` bytes) and malformed `.huff` headers (invalid magic bytes or truncated payloads) are caught cleanly with HTTP `400` / non-zero CLI exit codes and UI error messages.
- **Memory Safety**: Every dynamically allocated `HuffmanNode` and buffer is freed cleanly via `free_huffman_tree()` and cleanup helpers.

---

## Tech Stack

- **Backend & Web Server**: Standard C (C11) compiled with `gcc` (`-std=c11 -Wall -Wextra -O2`), using native Winsock2 (`-lws2_32` on Windows) / POSIX sockets (`<sys/socket.h>` on Linux/macOS)
- **Frontend**: Plain HTML5, CSS3, and Vanilla JavaScript (`type="module"`) + inline SVG

---

## Planned Project Structure

```text
File_Compressor/
├── Makefile                      # Builds build/huff and test runner
├── implementation_plan.md
├── README.md
├── src/
│   └── c/                        # 100% Pure C11 Backend
│       ├── huffman.h             # Shared structs & function prototypes
│       ├── frequency.c           # Person A: O(n) byte frequency counter
│       ├── min_heap.c            # Person A: Binary Min-Heap from scratch
│       ├── huffman_tree.c        # Person A: Greedy tree builder + merge step recorder
│       ├── code_table.c          # Person A: DFS prefix code generator + Shannon entropy
│       ├── encoder.c             # Person A: C BitWriter + .huff binary encoder
│       ├── decoder.c             # Person B: C BitReader + header validator + tree-walk decoder
│       ├── json_export.c         # Person B: JSON serializer + Base64 encoder
│       ├── http_server.c         # Person B: Pure C HTTP/1.1 server serving public/ & /api/*
│       └── main.c                # Person B: Entry point (Web server & CLI modes)
├── tests/
│   └── test_huffman.c            # Person B: Automated C round-trip & edge-case tests
└── public/                       # Plain HTML / CSS / Vanilla JS Frontend
    ├── index.html
    ├── styles.css
    └── js/
        ├── app.js                # Tab switching & fetch('/api/*') wiring
        ├── statsView.js          # Person A: Size reduction & Shannon entropy dashboard
        ├── freqTableView.js      # Person A: Sortable frequency & prefix code table
        ├── bitPreviewView.js     # Person A: 8-bit binary vs Huffman bitstream preview
        ├── treeSvgView.js        # Person B: Recursive SVG tree layout + DFS path highlight
        ├── stepPlayerView.js     # Person B: Min-Heap merge step-playback state machine
        └── decompressView.js     # Person B: .huff upload UI & restored .txt download
```

---

## Team Division (2 Contributors — Balanced Technical Split)

Both contributors own **core C programming + DSA logic** and **frontend visualization modules**:

- **Person A — C Compression Engine, BitWriter & Metrics UI**:
  - **C Backend**: `frequency.c`, `min_heap.c` (Binary Min-Heap from scratch), `huffman_tree.c` (tree builder + step snapshots + memory cleanup), `code_table.c` (DFS codes + Shannon entropy), and `encoder.c` (`BitWriter` + `.huff` encoder).
  - **Frontend**: `statsView.js`, `freqTableView.js`, and `bitPreviewView.js`.
- **Person B — C Decompression Engine, C HTTP Server, Tree Layout & Test Suite**:
  - **C Backend**: `decoder.c` (`BitReader` + `.huff` header parser/validator + tree-walk decoder), `json_export.c` (JSON + Base64), `http_server.c` (pure C HTTP server), `main.c`, and `tests/test_huffman.c`.
  - **Frontend**: `treeSvgView.js` (recursive SVG tree layout algorithm + DFS path highlight), `stepPlayerView.js` (merge playback state machine), and `decompressView.js`.

---

## Building & Running

### 1. Compile the C Backend

```powershell
# Windows (MinGW / GCC):
gcc -std=c11 -Wall -Wextra -O2 src/c/*.c -o build/huff.exe -lws2_32 -lm

# Linux / macOS:
gcc -std=c11 -Wall -Wextra -O2 src/c/*.c -o build/huff -lm
```

### 2. Run the Web App (Pure C Server)

```powershell
# Starts the built-in C HTTP server on http://localhost:8080
./build/huff.exe
```

Then open `http://localhost:8080` in your browser.

### 3. Run via CLI (Direct C Demo)

```powershell
# Compress a .txt file
./build/huff.exe compress sample.txt sample.huff

# Decompress back to .txt
./build/huff.exe decompress sample.huff restored.txt
```

### 4. Run C Tests (once implemented)

```powershell
make test
```

---

## Future Scope

- **PDF & Binary File Support**: Because the C engine already encodes raw bytes (`0–255`), relaxing the frontend `.txt` filter allows compressing any file into `.huff`; direct `.pdf` output would require PDF container stream recompression (`FlateDecode`) and image downsampling.
