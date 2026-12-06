/*
 * statsView.js (Person A)
 * Renders the measured compression and information-theory statistics.
 */

function statsFormatBytes(value) {
    const bytes = Number(value) || 0;
    if (bytes < 1024) return bytes + " B";
    if (bytes < 1024 * 1024) return (bytes / 1024).toFixed(2) + " KB";
    return (bytes / (1024 * 1024)).toFixed(2) + " MB";
}

function statsElement(tag, className, text) {
    const element = document.createElement(tag);
    if (className) element.className = className;
    if (text !== undefined) element.textContent = text;
    return element;
}

function renderStats(container, report) {
    container.replaceChildren();

    const original = Number(report.originalBytes) || 0;
    const total = Number(report.totalBytes) || 0;
    const payload = Number(report.payloadBytes) || 0;
    const header = Math.max(0, total - payload);
    const reduction = Number(report.reductionPercent) || 0;
    const ratio = Number(report.compressionRatio) || 0;
    const avgBits = Number(report.avgBits) || 0;
    const entropy = Number(report.entropy) || 0;
    const efficiency = Number(report.efficiencyPercent) || 0;

    const metrics = [
        ["Original size", statsFormatBytes(original)],
        [".huff file size", statsFormatBytes(total)],
        ["Encoded payload", statsFormatBytes(payload)],
        ["Header overhead", statsFormatBytes(header)],
        ["Size reduction", reduction.toFixed(2) + "%"],
        ["Compression ratio", ratio.toFixed(3) + " : 1"],
        ["Average code length", avgBits.toFixed(4) + " bits/byte"],
        ["Shannon entropy", entropy.toFixed(4) + " bits/byte"],
        ["Coding efficiency", efficiency.toFixed(2) + "%"]
    ];

    const grid = statsElement("div", "stats-grid");
    metrics.forEach(function (item) {
        const card = statsElement("div", "stat-item");
        card.appendChild(statsElement("div", "stat-label", item[0]));
        card.appendChild(statsElement("div", "stat-value", item[1]));
        grid.appendChild(card);
    });
    container.appendChild(grid);

    const comparison = statsElement("div", "stats-comparison");
    comparison.appendChild(statsElement("h3", "", "File size comparison"));

    const originalRow = statsElement("div", "stats-bar-row");
    originalRow.appendChild(statsElement("span", "stats-bar-label", "Original"));
    const originalTrack = statsElement("div", "stats-bar-track");
    const originalFill = statsElement("div", "stats-bar-fill original");
    originalFill.style.width = "100%";
    originalTrack.appendChild(originalFill);
    originalRow.appendChild(originalTrack);
    originalRow.appendChild(statsElement("span", "stats-bar-value", statsFormatBytes(original)));
    comparison.appendChild(originalRow);

    const compressedRow = statsElement("div", "stats-bar-row");
    compressedRow.appendChild(statsElement("span", "stats-bar-label", ".huff"));
    const compressedTrack = statsElement("div", "stats-bar-track");
    const compressedFill = statsElement("div", "stats-bar-fill compressed");
    const relativeWidth = original > 0 ? Math.max(0, Math.min(100, total / original * 100)) : 0;
    compressedFill.style.width = relativeWidth + "%";
    compressedTrack.appendChild(compressedFill);
    compressedRow.appendChild(compressedTrack);
    compressedRow.appendChild(statsElement("span", "stats-bar-value", statsFormatBytes(total)));
    comparison.appendChild(compressedRow);

    const outcome = original === 0
        ? "The input is empty, so no percentage reduction is defined."
        : (reduction >= 0
            ? "The complete .huff file is " + reduction.toFixed(2) + "% smaller than the input."
            : "The complete .huff file is " + Math.abs(reduction).toFixed(2) + "% larger than the input because of header overhead.");
    comparison.appendChild(statsElement("p", "stats-note", outcome));
    container.appendChild(comparison);

    const theory = statsElement("p", "stats-note");
    theory.textContent =
        "Shannon entropy is the theoretical lower bound for lossless average coding length. " +
        "The measured Huffman average is " + avgBits.toFixed(4) +
        " bits/byte, compared with entropy " + entropy.toFixed(4) + " bits/byte " +
        "and fixed-width encoding at 8 bits/byte.";
    container.appendChild(theory);
}
