// app.js (SHARED)
// Wires the page together: tab switching, uploading a file to the server,
// and calling each view's render function with the JSON report.

const treeSvg = document.getElementById("tree-svg");
const restoredTreeSvg = document.getElementById("restored-tree-svg");

// ---------------- Tabs ----------------

document.querySelectorAll(".tab-button").forEach(function (button) {
    button.addEventListener("click", function () {
        showTab(button.dataset.tab);
    });
});

function showTab(tabId) {
    document.querySelectorAll(".tab-button").forEach(function (b) {
        b.classList.toggle("active", b.dataset.tab === tabId);
    });
    document.querySelectorAll(".tab").forEach(function (tab) {
        tab.classList.toggle("active", tab.id === tabId);
    });
}

// ---------------- Error banner helpers ----------------

function showError(elementId, message) {
    const box = document.getElementById(elementId);
    box.textContent = "Error: " + message;
    box.classList.remove("hidden");
}

function clearError(elementId) {
    document.getElementById(elementId).classList.add("hidden");
}

// ---------------- Upload ----------------

// Sends the raw file bytes to /api/compress or /api/decompress.
// Returns the JSON report, or throws an Error with the server's message.
async function uploadFile(file, mode) {
    const url = "/api/" + mode + "?name=" + encodeURIComponent(file.name);
    const response = await fetch(url, { method: "POST", body: file });
    const data = await response.json();
    if (!response.ok) {
        throw new Error(data.error || "server error");
    }
    return data;
}

// Calls a view function only if its file is loaded, so the page still works
// while a teammate's view is not written yet.
function callView(functionName, container, ...args) {
    if (typeof window[functionName] === "function") {
        window[functionName](container, ...args);
    } else {
        container.textContent = "(" + functionName + " is not added yet)";
    }
}

// ---------------- Compress tab ----------------

document.getElementById("compress-input").addEventListener("change", async function (event) {
    const file = event.target.files[0];
    event.target.value = "";            // lets the same file be chosen again
    if (!file) return;

    clearError("compress-error");
    document.getElementById("compress-results").classList.add("hidden");
    document.getElementById("download-huff").classList.add("hidden");

    try {
        const report = await uploadFile(file, "compress");
        showCompressResults(report);
    } catch (error) {
        showError("compress-error", error.message);
    }
});

function showCompressResults(report) {
    const link = document.getElementById("download-huff");
    link.href = report.downloadUrl;
    link.download = report.fileName + ".huff";
    link.classList.remove("hidden");

    document.getElementById("compress-results").classList.remove("hidden");

    // Person A's views
    callView("renderStats", document.getElementById("stats"), report);
    callView("renderFreqTable", document.getElementById("freq-table"), report,
             function (byte) {
                 highlightPath(treeSvg, byte);
                 // bring the tree on screen so the highlighted path is visible
                 document.getElementById("tree-card").scrollIntoView({ behavior: "smooth", block: "nearest" });
             });

    // Person B's views
    renderTree(treeSvg, report.tree);
    renderStepPlayer(document.getElementById("step-player"), report, treeSvg);
}

document.getElementById("tree-reset").addEventListener("click", function () {
    resetTreeView(treeSvg);
});

// ---------------- Decompress tab ----------------

document.getElementById("decompress-input").addEventListener("change", async function (event) {
    const file = event.target.files[0];
    event.target.value = "";
    if (!file) return;

    clearError("decompress-error");
    document.getElementById("decompress-results").classList.add("hidden");

    try {
        const report = await uploadFile(file, "decompress");
        document.getElementById("decompress-results").classList.remove("hidden");
        renderDecompress(document.getElementById("decompress-view"), restoredTreeSvg, report);
    } catch (error) {
        showError("decompress-error", error.message);
    }
});

document.getElementById("restored-tree-reset").addEventListener("click", function () {
    resetTreeView(restoredTreeSvg);
});
