// decompressView.js (Person B)
// Shows the result of decompressing a .huff file: sizes, a download link,
// a preview of the restored text, and the tree rebuilt from the header.

const PREVIEW_CHARS = 3000;     // only show the start of very big files

// "notes.txt.huff" -> "notes.txt",  "data.huff" -> "data",  "x.bin" -> "x.bin.txt"
function restoredFileName(huffName) {
    if (huffName.toLowerCase().endsWith(".huff")) {
        return huffName.slice(0, -5);
    }
    return huffName + ".txt";
}

// Adds one "label: value" line to a list.
function addInfoRow(list, label, value) {
    const item = document.createElement("li");
    const strong = document.createElement("strong");
    strong.textContent = label + ": ";
    item.appendChild(strong);
    item.appendChild(document.createTextNode(value));
    list.appendChild(item);
}

async function renderDecompress(container, svg, report) {
    container.innerHTML = "";

    // 1. Sizes
    const list = document.createElement("ul");
    addInfoRow(list, "Uploaded file", report.fileName);
    addInfoRow(list, "Compressed size", report.compressedBytes + " bytes");
    addInfoRow(list, "Restored size", report.restoredBytes + " bytes");
    addInfoRow(list, "Distinct bytes", report.symbols.length);
    container.appendChild(list);

    // 2. Download link (the file was written by huff into /work/)
    const link = document.createElement("a");
    link.className = "button";
    link.href = report.downloadUrl;
    link.download = restoredFileName(report.fileName);
    link.textContent = "Download restored file (" + link.download + ")";
    container.appendChild(link);

    // 3. Tree rebuilt from the frequency table
    renderTree(svg, report.tree);

    // 4. Text preview. textContent (not innerHTML) so the text is never run as HTML.
    const heading = document.createElement("h3");
    heading.textContent = "Restored text preview";
    container.appendChild(heading);

    const pre = document.createElement("pre");
    pre.className = "restored-text";
    container.appendChild(pre);

    try {
        const response = await fetch(report.downloadUrl);
        const text = await response.text();
        if (text.length === 0) {
            pre.textContent = "(empty file)";
        } else if (text.length > PREVIEW_CHARS) {
            pre.textContent = text.slice(0, PREVIEW_CHARS) +
                "\n\n... (" + (text.length - PREVIEW_CHARS) + " more characters, download to see all)";
        } else {
            pre.textContent = text;
        }
    } catch (error) {
        pre.textContent = "Could not load the preview: " + error.message;
    }
}
