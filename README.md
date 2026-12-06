# Huffman File Compressor & Decompressor

A **Data Structures & Algorithms** course project.

- **All compression logic and data structures are written in C (C11):** frequency counting, a binary min-heap, Huffman tree (`malloc`'d nodes), DFS prefix codes, bit-level encoder and decoder.
- **Frontend:** plain HTML, CSS and JavaScript (no frameworks).
- **Bridge:** a tiny Python standard-library server (`server/server.py`) that serves the page and runs the C program for uploads. It contains **no** compression logic.

Upload a `.txt` to get a real, smaller binary `.huff` file. Upload a `.huff` to get back the exact original `.txt`. The page shows the metrics and visualizes the algorithm step by step.

Full design, shared `huffman.h`, work split and viva notes: [implementation_plan.md](implementation_plan.md).

---

## Features

- **Compression** `.txt` → `.huff` (bits packed 8 per byte) with download
- **Lossless decompression** `.huff` → original `.txt` with download, restored-text preview and rebuilt tree
- **Command-line mode:** `huff compress` / `huff decompress`, no browser needed
- **Metrics:** original size, total `.huff` size, payload-only size, % reduction, compression ratio, average bits/byte vs 8, Shannon entropy, coding efficiency
- **Frequency & code table:** byte labels (`Space`, `\n`, `\t`), count, probability, code, code length, bits saved; sortable; click a row to highlight its path in the tree
- **SVG Huffman tree** with `0`/`1` edge labels, zoom & pan, root-to-leaf path highlight
- **Step-by-step min-heap merge playback:** Reset / Prev / Play-Pause / Next / scrubber, with heap contents after every merge
- **Bit preview:** 8-bit ASCII vs Huffman bits for the first characters
- **Robust errors:** empty files, single-symbol files, corrupt or truncated `.huff` (HTTP 400 / exit code 1, red error banner)
- **Automated C round-trip tests**

---

## DSA Used

| Stage | Data structure / algorithm | Complexity |
| :--- | :--- | :--- |
| Frequency count | Array `freq[256]` indexed by byte | O(n) |
| Priority queue | Binary **min-heap** of `HuffmanNode*` (malloc'd array, written from scratch) | O(log k) per op |
| Tree building | Greedy merge of the two smallest nodes (`malloc` per node) | O(k log k) |
| Code generation | Recursive **DFS** (left = `0`, right = `1`) | O(k) |
| Encoding | BitWriter: `cur = (cur << 1) \| bit` | O(n · avg code length) |
| Decoding | BitReader + root-to-leaf tree walk | O(n · avg code length) |
| Memory cleanup | Post-order traversal `free_huffman_tree` | O(k) |
| Tree drawing | In-order x positions, depth y (JS + SVG) | O(k) |
| Optimality check | Shannon entropy `H = −Σ p log2 p` vs average code length | O(k) |

*n = file size in bytes, k ≤ 256 distinct byte values.*

---

## `.huff` File Format

| Field | Size | Meaning |
| :--- | :--- | :--- |
| Magic | 4 bytes | `"HUFF"` |
| Original size | 4 bytes (LE) | bytes in the original file |
| Symbol count `k` | 2 bytes (LE) | distinct byte values (0–256) |
| Frequency table | `k × 5` bytes | symbol (1 byte) + count (4 bytes) |
| Data | rest | Huffman bits packed MSB-first |

---

## Project Structure

```text
File_Compressor/
├── Makefile
├── samples/sample.txt
├── src/                      # C: all DSA logic
│   ├── huffman.h             # shared structs + prototypes
│   ├── frequency.c           # A
│   ├── min_heap.c            # A
│   ├── huffman_tree.c        # A
│   ├── code_table.c          # A
│   ├── encoder.c             # A
│   ├── decoder.c             # B
│   ├── json_export.c         # B
│   ├── file_util.c           # B
│   └── main.c                # B
├── server/server.py          # B  (Python standard library only)
├── tests/test_huffman.c      # B
└── public/
    ├── index.html, styles.css
    └── js/
        ├── app.js, labels.js                                # shared
        ├── statsView.js, freqTableView.js, bitPreviewView.js # A
        └── treeSvgView.js, stepPlayerView.js, decompressView.js # B
```

## Team Split

- **Person A: Compression engine and metrics UI.** Frequency counter, min-heap, tree builder + merge-step recorder + `free_huffman_tree`, DFS codes + entropy, BitWriter / `.huff` encoder. Views: stats, frequency table, bit preview.
- **Person B: Decompression engine, glue, tests and tree/playback UI.** BitReader + header validation + tree-walk decoder, JSON report writer, file helpers, `main.c` CLI, `server.py`, C test suite. Views: SVG tree (zoom/pan/path highlight), merge-step player, decompress view.

---

## Build & Run

Requirements: `gcc` (MinGW on Windows) and Python 3.

```powershell
make
python server/server.py
```

Open http://localhost:8000.

Command line only:

```powershell
./build/huff.exe compress samples/sample.txt out.huff report.json
./build/huff.exe decompress out.huff back.txt
fc /b samples\sample.txt back.txt
make test
```

---

## Future Scope

- The C engine is byte-based, so `.pdf` and other binary files already compress to `.huff`. Only the upload filter would need to change.
- `server.py` could be replaced by a C HTTP server if a 100% C stack is required.
