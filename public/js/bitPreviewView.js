/*
 * bitPreviewView.js (Person A)
 * Shows a readable preview of fixed-width bytes versus Huffman codes.
 * This is only a visualization: the .huff file stores packed binary bytes.
 */

function renderBitPreview(container, report) {
    container.replaceChildren();

    const preview = Array.isArray(report.preview) ? report.preview : [];
    if (preview.length === 0) {
        container.textContent = "No encoded bytes to preview (empty input).";
        return;
    }

    const intro = document.createElement("p");
    intro.className = "hint";
    intro.textContent = "Preview of the first " + preview.length +
        " input byte(s). Fixed-width encoding uses 8 bits per byte.";
    container.appendChild(intro);

    const table = document.createElement("table");
    table.className = "bit-preview-table";
    const thead = document.createElement("thead");
    const heading = document.createElement("tr");
    ["Symbol", "Byte value", "Fixed 8-bit code", "Huffman code", "Bits saved"].forEach(function (label) {
        const th = document.createElement("th");
        th.textContent = label;
        heading.appendChild(th);
    });
    thead.appendChild(heading);
    table.appendChild(thead);

    const tbody = document.createElement("tbody");
    let huffmanBits = 0;

    preview.forEach(function (item) {
        const byte = Number(item.byte);
        const code = String(item.code || "");
        const fixed = byte.toString(2).padStart(8, "0");
        const saved = 8 - code.length;
        huffmanBits += code.length;

        const row = document.createElement("tr");
        [
            byteLabel(byte),
            "0x" + byte.toString(16).toUpperCase().padStart(2, "0"),
            fixed,
            code,
            (saved >= 0 ? "+" : "") + saved
        ].forEach(function (value, index) {
            const cell = document.createElement("td");
            cell.textContent = value;
            if (index === 2 || index === 3) cell.className = "mono bit-string";
            row.appendChild(cell);
        });
        tbody.appendChild(row);
    });

    table.appendChild(tbody);
    container.appendChild(table);

    const fixedBits = preview.length * 8;
    const summary = document.createElement("p");
    summary.className = "stats-note";
    summary.textContent = "Preview totals: " + fixedBits + " fixed-width bits versus " +
        huffmanBits + " Huffman bits (" + (fixedBits - huffmanBits) +
        " bits saved across these preview bytes).";
    container.appendChild(summary);

    const note = document.createElement("p");
    note.className = "hint";
    note.textContent =
        "The strings above are displayed for learning only. The .huff payload is stored as packed bytes, " +
        "with the first encoded bit in the most-significant position; it is not stored as ASCII '0' and '1' characters.";
    container.appendChild(note);
}
