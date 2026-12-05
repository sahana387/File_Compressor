# Huffman File Compressor & Decompressor — Two-Person Implementation Plan

A zero-framework web application for a Data Structures & Algorithms (DSA) course built with **plain HTML, CSS, and Vanilla JavaScript (ES Modules)**. It compresses `.txt` files using **Huffman Coding**, outputs a downloadable `.huff` binary file, supports **full `.huff` decompression** back to `.txt`, displays compression & information-theory metrics, and renders an interactive visualization of the algorithm for evaluators.

Both contributors share **equal algorithmic, bit-level, and UI engineering responsibilities**—no one is stuck doing "just HTML/CSS."

---

## 1. Tech Stack & Architecture (No Frameworks, No Build Step)

- **Frontend**: Plain `index.html` + `styles.css` + modular Vanilla JavaScript (`type="module"`).
- **Core Algorithm Layer**: Pure JavaScript ES modules with **zero DOM/UI dependencies**, directly testable in Node.js (`node --test`).
- **Visualization**: Vanilla JS generating **SVG** elements (`document.createElementNS("http://www.w3.org/2000/svg", ...)`) using a custom recursive binary tree layout algorithm + interactive playback state machine.
- **File I/O**: Browser `File.text()`, `File.arrayBuffer()`, `Uint8Array`, `DataView`, and `Blob` download URLs.
- **How to Run**: Serve the folder with any static server (e.g., VS Code **Live Server** or `python -m http.server`) so browser ES modules load cleanly.

### High-Level Data Flow

```mermaid
flowchart LR
    subgraph PersonA["Person A: Compression Engine & Metrics"]
        A["Upload .txt"] --> B["Frequency Map O(n)"]
        B --> C["Custom Binary Min-Heap O(k log k)"]
        C --> D["Huffman Tree + Merge Log"]
        D --> E["DFS Prefix Codes"]
        E --> F["BitWriter + .huff Encoder"]
        B --> G["Shannon Entropy & Stats"]
    end

    subgraph PersonB["Person B: Decompression Engine & Tree/Step Algorithms"]
        F --> H["Download .huff"]
        I["Upload .huff"] --> J["Binary Header Parser & Validator"]
        J --> K["Rebuild Tree & BitReader Decoder"]
        K --> L["Restore .txt + Round-Trip Tests"]
        D --> M["Recursive Tree Layout Algorithm (SVG)"]
        D --> N["Heap Merge Step-Playback Engine"]
    end
```

### Project Directory Structure & File Ownership

```text
File_Compressor/
├── index.html                    # Shared Day-1 shell (Compress & Decompress sections)
├── styles.css                    # Shared clean CSS layout & variables
├── package.json                  # { "type": "module" } for `node --test`
├── src/
│   ├── core/
│   │   ├── types.js              # SHARED: JSDoc contracts agreed on Day 1
│   │   ├── frequency.js          # PERSON A: O(n) character frequency analyzer
│   │   ├── minHeap.js            # PERSON A: Binary Min-Heap from scratch
│   │   ├── huffmanTree.js        # PERSON A: Greedy tree builder + merge step recorder
│   │   ├── codeTable.js          # PERSON A: DFS prefix code generator
│   │   ├── entropy.js            # PERSON A: Shannon entropy & coding efficiency math
│   │   ├── encoder.js            # PERSON A: BitWriter + .huff binary header encoder
│   │   └── decoder.js            # PERSON B: BitReader + binary parser + tree-walk decoder
│   ├── ui/
│   │   ├── app.js                # SHARED: Mode switcher & wiring
│   │   ├── statsView.js          # PERSON A: Size reduction & Shannon entropy dashboard
│   │   ├── freqTableView.js      # PERSON A: Sortable frequency & prefix code table
│   │   ├── bitPreviewView.js     # PERSON A: 8-bit ASCII vs Huffman bitstream breakdown
│   │   ├── treeSvgView.js        # PERSON B: Recursive SVG tree layout + DFS path highlight
│   │   ├── stepPlayerView.js     # PERSON B: Min-Heap merge step-playback state machine
│   │   └── decompressView.js     # PERSON B: .huff upload, validation, restored .txt download
│   ├── mocks/
│   │   └── mockResult.js         # SHARED Day-1 mock data so both build independently
│   └── tests/
│       └── huffman.test.js       # PERSON B: Automated round-trip, edge-case & benchmark suite
├── implementation_plan.md
└── README.md
```

---

## 2. Shared Contract (Agree Together First — ~1 Hour)

Both teammates agree on `src/core/types.js` and the binary `.huff` format before splitting up, plus build the basic `index.html` / `styles.css` skeleton together.

### `compressText(text, fileName)` Return Object (Produced by Person A, Consumed by Both UIs)

```js
{
  fileName: "sample.txt",
  originalSizeBytes: 1024,
  compressedPayloadBytes: 512,   // Pure encoded bitstream size (excluding header)
  compressedTotalBytes: 560,     // Actual downloadable .huff file size (header + payload)
  reductionPercent: 45.31,
  avgBitsPerSymbol: 4.0,
  shannonEntropy: 3.88,          // Theoretical lower bound H = -sum(p * log2(p))
  codingEfficiencyPercent: 97.0, // (shannonEntropy / avgBitsPerSymbol) * 100
  compressedBlob: Blob,          // Downloadable "sample.txt.huff"

  frequencies: [
    { char: "e", codePoint: 101, count: 120, probability: 0.117, code: "10", bitsSaved: 720 }
  ],
  treeRoot: HuffmanNode,         // { id, char, freq, left, right }
  buildSteps: [
    {
      stepIndex: 1,
      leftNode: { id, label, freq },
      rightNode: { id, label, freq },
      mergedNode: { id, label, freq },
      heapSnapshot: [ { id, label, freq }, ... ]
    }
  ],
  preview: {
    sampleText: "hello...",
    tokens: [ { char: "h", asciiBits: "01101000", huffmanBits: "101" } ]
  }
}
```

### `decompressHuff(arrayBuffer, fileName)` Return Object (Produced by Person B)

```js
{
  restoredFileName: "sample.txt",
  compressedSizeBytes: 560,
  restoredSizeBytes: 1024,
  restoredText: "hello...",
  restoredBlob: Blob,            // UTF-8 Blob ready to download as .txt
  treeRoot: HuffmanNode,         // Reconstructed tree (rendered via Person B's treeSvgView!)
  frequencies: [ ... ]
}
```

### Binary `.huff` File Format (Shared Encoder/Decoder Spec)

1. **Magic Bytes** (`4 bytes`): `"HUFF"` (`0x48 0x55 0x46 0x46`).
2. **Original Character Count** (`4 bytes`, `Uint32`): Exact symbol count so trailing padding bits in the last byte are ignored on decode.
3. **Unique Symbol Count $k$** (`2 bytes`, `Uint16`): Number of distinct symbols.
4. **Frequency Table** ($k$ entries): UTF-8 byte length (`1 byte`) + UTF-8 char bytes (`1–4 bytes`) + count (`4 bytes`, `Uint32`).
5. **Packed Bitstream** (`ceil(totalBits / 8)` bytes): Bits packed MSB-first into a `Uint8Array`.

> [!NOTE]
> **Small-file overhead note:** On very small `.txt` files (under ~100 bytes), the `.huff` header can make the total downloadable `.huff` file slightly larger than the original `.txt`. Showing **both** *Total `.huff` Size (with header)* and *Encoded Payload Size (bits only)* makes this transparent to evaluators.

---

## 3. Balanced Work Split Across Two People

### Person A — Compression Engine, Bit-Packing & Information-Theory Metrics

**Technically owns:** Priority Queue & Tree Construction DSA, Bitwise Encoding, Shannon Entropy Math, and Compress Metrics/Table/Bitstream UI.

1. **Frequency Analyzer (`src/core/frequency.js`)**
   - Count UTF-8 code points in $O(n)$ using `Map` (`for (const ch of text)`).
   - Sort deterministically by `(count ASC, codePoint ASC)` so encoder & decoder always break ties identically.
2. **Custom Binary Min-Heap (`src/core/minHeap.js`)**
   - Array-backed binary heap implemented from scratch (`push`, `pop`, `peek`, `size`, `_bubbleUp`, `_sinkDown`) with deterministic tie-breaking.
3. **Huffman Tree Builder + Step Recorder (`src/core/huffmanTree.js`)**
   - Greedy $O(k \log k)$ tree construction recording `buildSteps[]` snapshots at each merge.
   - Export `buildHuffmanTree(frequencies)` cleanly so Person B's decoder can reuse it to reconstruct the identical tree from the `.huff` header!
   - Handle edge cases: empty input validation and single-unique-character files (code `"0"`).
4. **DFS Prefix Code Table (`src/core/codeTable.js`)**
   - Recursive DFS (`left = "0"`, `right = "1"`) returning `Map<char, bitString>`.
5. **BitWriter & Binary `.huff` Encoder (`src/core/encoder.js`)**
   - Implement `BitWriter` (packs bits MSB-first into `Uint8Array` using bitwise shifts & masks `<<`, `|`).
   - Serialize `.huff` header using `DataView` and `TextEncoder`.
   - Export `compressText(text, fileName)`.
6. **Shannon Entropy & Compression Analytics (`src/core/entropy.js` + `statsView.js`, `freqTableView.js`, `bitPreviewView.js`)**
   - Compute Shannon Entropy $H = -\sum p_i \log_2(p_i)$ and Huffman coding efficiency $(H / \bar{L}) \times 100\%$.
   - Render the Stats Dashboard, sortable Frequency & Code Table (with row-click callback to highlight paths in Person B's SVG tree), and 8-bit ASCII vs. Huffman Bitstream Preview.

---

### Person B — Binary Decompression Engine, Tree Layout Algorithms & Interactive Visualizer

**Technically owns:** Binary Header Parsing, Bitwise Tree-Walk Decoding, Recursive Tree-Drawing Algorithm, Playback State Machine, and Automated Test/Benchmark Suite.

1. **BitReader & Binary `.huff` Parser (`src/core/decoder.js`)**
   - Implement `BitReader` (extracts bits MSB-first from `Uint8Array` using bitwise masks `>>`, `&`).
   - Parse and validate `.huff` binary headers using `DataView` and `TextDecoder` (reject invalid magic bytes, truncated buffers, or corrupt headers cleanly).
2. **Tree-Walk Decoder (`src/core/decoder.js`)**
   - Reconstruct the identical Huffman tree from parsed header frequencies using `buildHuffmanTree()`.
   - Walk the tree bit-by-bit (`0` → left, `1` → right) until reaching `originalCharCount` symbols (handling the single-node tree edge case without infinite loops).
   - Export `decompressHuff(arrayBuffer, fileName)`.
3. **Recursive Binary Tree Layout Algorithm (`src/ui/treeSvgView.js`)**
   - Implement an in-order leaf-spacing + depth-level **binary tree layout algorithm** that computes collision-free `(x, y)` coordinates for any Huffman tree shape.
   - Generate crisp inline SVG (`<line>`, `<circle>`, `<rect>`, `<text>`) with `0`/`1` edge labels, zoom/pan math (`+`, `-`, `Reset`), and **DFS root-to-leaf path highlighting** when a user clicks a leaf or table row.
4. **Heap Merge Playback State Machine (`src/ui/stepPlayerView.js`)**
   - Build an interactive state machine (`Reset`, `Prev`, `Play/Pause`, `Next`, speed/scrubber) over `buildSteps[]` showing which two nodes were popped from the Min-Heap, the new merged node, and the live priority queue state.
5. **Decompression UI (`src/ui/decompressView.js`)**
   - Handle `.huff` upload, display compression/restoration summary, render the reconstructed Huffman tree (reusing `treeSvgView.js`), show a text preview, and provide **"Download Restored (.txt)"**.
6. **Automated Round-Trip Test & Benchmark Suite (`src/tests/huffman.test.js`)**
   - Write `node --test` suites verifying `decompressHuff(compressText(x)) === x` across empty inputs, single-character strings (`"aaaa"`), whitespace/newlines, Unicode/emojis, corrupt `.huff` rejection, and large `.txt` performance benchmarks (100 KB+ / 1 MB+).

---

## 4. Phased Timeline & Git Workflow

| Phase | Joint (Day 1) | Person A | Person B |
| :--- | :--- | :--- | :--- |
| **Phase 1: Contract & Shell** | `index.html`, `styles.css`, `types.js`, `mockResult.js` | `frequency.js`, `minHeap.js` | `BitReader` skeleton, `treeSvgView.js` layout algorithm (tested on mock tree) |
| **Phase 2: Core Algorithms** | — | `huffmanTree.js`, `codeTable.js`, `entropy.js`, `encoder.js` | `decoder.js`, `stepPlayerView.js` |
| **Phase 3: UI Integration** | Wire `app.js` | `statsView.js`, `freqTableView.js`, `bitPreviewView.js` | `decompressView.js`, connect row-click → SVG path highlight |
| **Phase 4: Verification** | End-to-end demo polish | Benchmark & edge-case fixes | `huffman.test.js` round-trip & corrupt-file test suite |

### Git Workflow (Zero Merge Conflicts)
- Day 1: Both collaborate on `main` for `index.html`, `styles.css`, `src/core/types.js`, and `src/mocks/mockResult.js`.
- Parallel work: Every remaining file in `src/core/`, `src/ui/`, and `src/tests/` has a **single clear owner**, so Person A (`feat/encoder-metrics`) and Person B (`feat/decoder-visualizer`) never edit the same module simultaneously.

---

## 5. Future Extension: Adding `.pdf` Support Later

- **Raw Binary Mode**: Switch input reading from UTF-8 characters to `0–255` raw bytes (`Uint8Array`)—reusing `minHeap.js`, `huffmanTree.js`, `encoder.js`, and `decoder.js`.
- **Direct `.pdf` Output**: Requires container parsing + stream re-compression (`FlateDecode`) and image downsampling (`pdf-lib`).
