/*
 * freqTableView.js (Person A)
 * One sortable table with a row per distinct byte in the file:
 *   Character | Byte code | Fixed 8-bit code | Frequency | Huffman code | Code length | Bits saved
 * Clicking a row selects it and asks the tree view to highlight that
 * character's root-to-leaf path.
 */

function renderFreqTable(container, report, onRowClick) {
    container.replaceChildren();

    const symbols = Array.isArray(report.symbols) ? report.symbols.slice() : [];
    if (symbols.length === 0) {
        container.textContent = "No symbols: the input file is empty.";
        return;
    }

    // Small helpers so every column computes its value the same way.
    function codeOf(s) { return String(s.code || ""); }
    function bitsSavedOf(s) { return Number(s.count) * (8 - codeOf(s).length); }
    function hex(b) { return "0x" + b.toString(16).toUpperCase().padStart(2, "0"); }

    // Each column: what to show in the cell (text) and what to sort by (value).
    const columns = [
        { key: "char",   label: "Character",
          value: function (s) { return byteLabel(Number(s.byte)); },
          text:  function (s) { return byteLabel(Number(s.byte)); } },
        { key: "byte",   label: "Byte code",
          value: function (s) { return Number(s.byte); },
          text:  function (s) { return Number(s.byte) + " (" + hex(Number(s.byte)) + ")"; } },
        { key: "fixed",  label: "Fixed 8-bit code", mono: true,
          value: function (s) { return Number(s.byte); },
          text:  function (s) { return Number(s.byte).toString(2).padStart(8, "0"); } },
        { key: "count",  label: "Frequency",
          value: function (s) { return Number(s.count); },
          text:  function (s) { return Number(s.count).toLocaleString(); } },
        { key: "code",   label: "Huffman code", mono: true,
          value: function (s) { return codeOf(s); },
          text:  function (s) { return codeOf(s); } },
        { key: "length", label: "Code length",
          value: function (s) { return codeOf(s).length; },
          text:  function (s) { return String(codeOf(s).length); } },
        { key: "saved",  label: "Bits saved",
          value: function (s) { return bitsSavedOf(s); },
          text:  function (s) { return bitsSavedOf(s).toLocaleString(); } }
    ];

    let sortKey = "count";       // start with the most frequent character on top
    let ascending = false;
    let selectedByte = null;     // byte of the clicked row, kept across re-sorts

    const maxCount = Math.max.apply(null, symbols.map(function (s) { return Number(s.count); }));
    const totalCount = symbols.reduce(function (sum, s) { return sum + Number(s.count || 0); }, 0);
    const totalSaved = symbols.reduce(function (sum, s) { return sum + bitsSavedOf(s); }, 0);

    const summary = document.createElement("p");
    summary.className = "freq-summary";
    summary.textContent = symbols.length + " unique character(s), " +
        totalCount.toLocaleString() + " total byte(s). Fixed 8-bit encoding needs " +
        (totalCount * 8).toLocaleString() + " bits; Huffman saves " +
        totalSaved.toLocaleString() + " of them.";
    container.appendChild(summary);

    const table = document.createElement("table");
    table.className = "frequency-table";
    const thead = document.createElement("thead");
    const headerRow = document.createElement("tr");

    columns.forEach(function (column) {
        const th = document.createElement("th");
        const button = document.createElement("button");
        button.type = "button";
        button.className = "table-sort";
        button.textContent = column.label;
        button.addEventListener("click", function () {
            if (sortKey === column.key) {
                ascending = !ascending;            // same column again: flip direction
            } else {
                sortKey = column.key;
                ascending = column.key === "char" || column.key === "code";   // text: A→Z first
            }
            drawRows();
        });
        th.appendChild(button);
        headerRow.appendChild(th);
    });

    thead.appendChild(headerRow);
    table.appendChild(thead);

    const tbody = document.createElement("tbody");
    table.appendChild(tbody);
    container.appendChild(table);

    function drawRows() {
        const sortColumn = columns.find(function (c) { return c.key === sortKey; });
        const sorted = symbols.slice().sort(function (a, b) {
            const av = sortColumn.value(a);
            const bv = sortColumn.value(b);
            const comparison = (typeof av === "number" && typeof bv === "number")
                ? av - bv
                : String(av).localeCompare(String(bv));
            return ascending ? comparison : -comparison;
        });

        tbody.replaceChildren();
        sorted.forEach(function (symbol) {
            const byte = Number(symbol.byte);
            const row = document.createElement("tr");
            row.tabIndex = 0;                                   // reachable with Tab key
            if (Number(symbol.count) === maxCount) row.classList.add("most-frequent");
            if (byte === selectedByte) row.classList.add("selected");

            columns.forEach(function (column) {
                const cell = document.createElement("td");
                cell.textContent = column.text(symbol);
                if (column.mono) cell.className = "mono";
                row.appendChild(cell);
            });

            function selectRow() {
                selectedByte = byte;
                tbody.querySelectorAll("tr.selected").forEach(function (r) {
                    r.classList.remove("selected");
                });
                row.classList.add("selected");
                if (typeof onRowClick === "function") onRowClick(byte);
            }
            row.addEventListener("click", selectRow);
            row.addEventListener("keydown", function (event) {
                if (event.key === "Enter" || event.key === " ") {
                    event.preventDefault();
                    selectRow();
                }
            });
            tbody.appendChild(row);
        });
    }

    drawRows();
}
