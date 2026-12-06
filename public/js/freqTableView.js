/*
 * freqTableView.js (Person A)
 * Sortable byte-frequency/code table. Selecting a row asks the tree view
 * to highlight the corresponding root-to-leaf path.
 */

function renderFreqTable(container, report, onRowClick) {
    container.replaceChildren();

    const symbols = Array.isArray(report.symbols) ? report.symbols.slice() : [];
    if (symbols.length === 0) {
        container.textContent = "No symbols: the input file is empty.";
        return;
    }

    const columns = [
        { key: "byte", label: "Byte", value: function (s) { return Number(s.byte); } },
        { key: "label", label: "Symbol", value: function (s) { return byteLabel(Number(s.byte)); } },
        { key: "count", label: "Frequency", value: function (s) { return Number(s.count); } },
        { key: "probability", label: "Probability", value: function (s) { return Number(s.probability); } },
        { key: "code", label: "Huffman code", value: function (s) { return String(s.code || ""); } },
        { key: "length", label: "Code length", value: function (s) { return String(s.code || "").length; } },
        { key: "bitsSaved", label: "Bits saved", value: function (s) {
            return Number(s.count) * (8 - String(s.code || "").length);
        } }
    ];

    let sortKey = "count";
    let ascending = false;

    const summary = document.createElement("p");
    summary.className = "freq-summary";
    const totalCount = symbols.reduce(function (sum, item) {
        return sum + Number(item.count || 0);
    }, 0);
    summary.textContent = symbols.length + " unique byte value(s), " +
        totalCount.toLocaleString() + " total byte(s). Click a heading to sort; click a row to highlight its tree path.";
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
                ascending = !ascending;
            } else {
                sortKey = column.key;
                ascending = column.key === "label" || column.key === "code";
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
        const selectedColumn = columns.find(function (column) {
            return column.key === sortKey;
        });
        const sorted = symbols.slice().sort(function (a, b) {
            const av = selectedColumn.value(a);
            const bv = selectedColumn.value(b);
            let comparison;
            if (typeof av === "number" && typeof bv === "number") {
                comparison = av - bv;
            } else {
                comparison = String(av).localeCompare(String(bv));
            }
            return ascending ? comparison : -comparison;
        });

        tbody.replaceChildren();
        sorted.forEach(function (symbol) {
            const byte = Number(symbol.byte);
            const code = String(symbol.code || "");
            const row = document.createElement("tr");
            row.tabIndex = 0;
            row.className = Number(symbol.count) === Math.max.apply(null,
                symbols.map(function (s) { return Number(s.count); }))
                ? "most-frequent" : "";

            const values = [
                "0x" + byte.toString(16).toUpperCase().padStart(2, "0"),
                byteLabel(byte),
                Number(symbol.count).toLocaleString(),
                (Number(symbol.probability) * 100).toFixed(2) + "%",
                code,
                String(code.length),
                (Number(symbol.count) * (8 - code.length)).toLocaleString()
            ];

            values.forEach(function (value, index) {
                const cell = document.createElement("td");
                cell.textContent = value;
                if (index === 0 || index === 4) cell.className = "mono";
                row.appendChild(cell);
            });

            function selectRow() {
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
