// labels.js (SHARED)
// Turns a byte value (0..255) into something readable for tables and the tree.

function byteLabel(b) {
    if (b === 32) return "Space";
    if (b === 10) return "\\n";
    if (b === 13) return "\\r";
    if (b === 9) return "\\t";
    // Other control characters and bytes above 127 (parts of UTF-8 letters)
    // cannot be shown as one character, so show them in hex, e.g. 0xC3.
    if (b < 32 || b >= 127) {
        return "0x" + b.toString(16).toUpperCase().padStart(2, "0");
    }
    return String.fromCharCode(b);
}
