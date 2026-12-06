// treeSvgView.js (Person B)
// Draws the Huffman tree as SVG and handles zoom/pan and highlighting.
//
// LAYOUT ALGORITHM (no overlaps):
//   - Walk the tree in-order (left subtree, node, right subtree).
//   - Every LEAF gets the next free column: x = column * X_GAP.
//     Leaves never share a column, so they never overlap.
//   - Every INTERNAL node sits in the middle of its two children.
//   - y = depth * Y_GAP (root at the top).

const SVG_NS = "http://www.w3.org/2000/svg";
const X_GAP = 46;       // space between leaf columns
const Y_GAP = 70;       // space between levels
const RADIUS = 17;      // circle size
const MARGIN = 40;      // empty space around the tree

// ---------------- Layout ----------------

// Returns a "layout tree": same shape as the real tree, but every item
// also has x and y. Example item: { node, x, y, left, right }.
function layoutTree(root) {
    let nextColumn = 0;

    function place(node, depth) {
        if (node === null) return null;

        const item = { node: node, y: depth * Y_GAP, left: null, right: null };
        if (node.symbol !== -1) {
            item.x = nextColumn * X_GAP;            // leaf: next free column
            nextColumn++;
        } else {
            item.left = place(node.left, depth + 1);
            item.right = place(node.right, depth + 1);
            item.x = (item.left.x + item.right.x) / 2;   // middle of children
        }
        return item;
    }

    const layout = place(root, 0);
    return { root: layout, columns: nextColumn };
}

// Height of the tree in levels (a single node has depth 0).
function treeDepth(item) {
    if (item === null || item.left === null) return 0;
    return 1 + Math.max(treeDepth(item.left), treeDepth(item.right));
}

// ---------------- Drawing ----------------

// Makes one SVG element with the given attributes.
function svgElement(tag, attributes) {
    const element = document.createElementNS(SVG_NS, tag);
    for (const name in attributes) {
        element.setAttribute(name, attributes[name]);
    }
    return element;
}

// Draws the lines from each node to its children, with 0 / 1 labels.
function drawEdges(group, item) {
    if (item.left === null) return;       // leaves have no edges

    [[item.left, "0"], [item.right, "1"]].forEach(function (pair) {
        const child = pair[0];
        const bit = pair[1];
        group.appendChild(svgElement("line", {
            x1: item.x, y1: item.y, x2: child.x, y2: child.y,
            class: "tree-edge",
            "data-parent": item.node.id,
            "data-child": child.node.id
        }));
        const label = svgElement("text", {
            x: (item.x + child.x) / 2 + (bit === "0" ? -8 : 8),
            y: (item.y + child.y) / 2,
            class: "tree-edge-label",
            "data-parent": item.node.id
        });
        label.textContent = bit;
        group.appendChild(label);
        drawEdges(group, child);
    });
}

// Draws every node: a circle with its frequency, plus the character under leaves.
function drawNodes(group, item) {
    if (item === null) return;

    const isLeaf = item.node.symbol !== -1;
    const g = svgElement("g", {
        class: isLeaf ? "tree-node leaf" : "tree-node",
        "data-id": item.node.id
    });

    g.appendChild(svgElement("circle", { cx: item.x, cy: item.y, r: RADIUS }));

    const freqText = svgElement("text", { x: item.x, y: item.y + 4 });
    freqText.textContent = item.node.freq;
    g.appendChild(freqText);

    if (isLeaf) {
        const label = svgElement("text", { x: item.x, y: item.y + RADIUS + 14, class: "leaf-label" });
        label.textContent = byteLabel(item.node.symbol);
        g.appendChild(label);
    }

    // Hover tooltip
    const title = svgElement("title", {});
    title.textContent = (isLeaf ? "'" + byteLabel(item.node.symbol) + "' " : "internal ") +
                        "node #" + item.node.id + ", freq " + item.node.freq;
    g.appendChild(title);

    group.appendChild(g);
    drawNodes(group, item.left);
    drawNodes(group, item.right);
}

// Clears the SVG and draws the whole tree. treeRoot may be null (empty file).
function renderTree(svg, treeRoot) {
    svg.innerHTML = "";
    svg.treeRoot = treeRoot;              // remembered for highlightPath()

    if (treeRoot === null) {
        svg.setAttribute("viewBox", "0 0 400 100");
        svg.dataset.initialViewBox = "0 0 400 100";
        const text = svgElement("text", { x: 20, y: 50 });
        text.textContent = "Empty file: there is no tree.";
        svg.appendChild(text);
        return;
    }

    const layout = layoutTree(treeRoot);
    const width = (layout.columns - 1) * X_GAP + 2 * MARGIN;
    const height = treeDepth(layout.root) * Y_GAP + 2 * MARGIN + 20;

    // One group shifted by MARGIN so nothing touches the border.
    const group = svgElement("g", { transform: "translate(" + MARGIN + "," + MARGIN + ")" });
    drawEdges(group, layout.root);        // edges first, so circles are drawn on top
    drawNodes(group, layout.root);
    svg.appendChild(group);

    const viewBox = "0 0 " + width + " " + height;
    svg.setAttribute("viewBox", viewBox);
    svg.dataset.initialViewBox = viewBox;
    enableZoomPan(svg);
}

// ---------------- Zoom & pan ----------------
// The viewBox says which part of the drawing is visible.
// Smaller viewBox = zoomed in. Moving its x/y = panning.

function enableZoomPan(svg) {
    if (svg.dataset.zoomReady) return;    // add the listeners only once
    svg.dataset.zoomReady = "yes";

    svg.addEventListener("wheel", function (event) {
        event.preventDefault();
        const box = svg.viewBox.baseVal;
        const scale = event.deltaY > 0 ? 1.15 : 1 / 1.15;   // wheel down = zoom out
        const centerX = box.x + box.width / 2;
        const centerY = box.y + box.height / 2;
        box.width *= scale;
        box.height *= scale;
        box.x = centerX - box.width / 2;
        box.y = centerY - box.height / 2;
    });

    let dragging = false;
    let lastX = 0;
    let lastY = 0;

    svg.addEventListener("mousedown", function (event) {
        dragging = true;
        lastX = event.clientX;
        lastY = event.clientY;
    });

    svg.addEventListener("mousemove", function (event) {
        if (!dragging) return;
        const box = svg.viewBox.baseVal;
        // How many drawing units one screen pixel is worth.
        const unitsPerPixel = Math.max(box.width / svg.clientWidth, box.height / svg.clientHeight);
        box.x -= (event.clientX - lastX) * unitsPerPixel;
        box.y -= (event.clientY - lastY) * unitsPerPixel;
        lastX = event.clientX;
        lastY = event.clientY;
    });

    svg.addEventListener("mouseup", function () { dragging = false; });
    svg.addEventListener("mouseleave", function () { dragging = false; });
}

function resetTreeView(svg) {
    if (svg.dataset.initialViewBox) {
        svg.setAttribute("viewBox", svg.dataset.initialViewBox);
    }
}

// ---------------- Highlighting ----------------

// Removes every highlight class from the tree.
function clearHighlights(svg) {
    svg.querySelectorAll(".path, .step, .step-new, .future").forEach(function (el) {
        el.classList.remove("path", "step", "step-new", "future");
    });
}

// DFS: returns the list of node ids from the root down to the leaf
// holding `byte`, or null if that byte is not in the tree.
function findPath(node, byte) {
    if (node === null) return null;
    if (node.symbol === byte) return [node.id];
    if (node.symbol !== -1) return null;          // a different leaf

    const leftPath = findPath(node.left, byte);
    if (leftPath !== null) return [node.id].concat(leftPath);
    const rightPath = findPath(node.right, byte);
    if (rightPath !== null) return [node.id].concat(rightPath);
    return null;
}

// Highlights the root-to-leaf path of one byte (used by the table row click).
function highlightPath(svg, byte) {
    clearHighlights(svg);
    const path = findPath(svg.treeRoot || null, byte);
    if (path === null) return;

    path.forEach(function (id, index) {
        svg.querySelector('.tree-node[data-id="' + id + '"]').classList.add("path");
        if (index > 0) {
            const edge = svg.querySelector('.tree-edge[data-parent="' + path[index - 1] +
                                           '"][data-child="' + id + '"]');
            edge.classList.add("path");
        }
    });
}

// Used by the step player: marks the 2 popped nodes and the new merged node,
// and fades out internal nodes that have not been created yet (id > newId).
function highlightStep(svg, poppedIds, newId) {
    clearHighlights(svg);

    svg.querySelectorAll(".tree-node").forEach(function (g) {
        if (Number(g.dataset.id) > newId) g.classList.add("future");
    });
    svg.querySelectorAll(".tree-edge, .tree-edge-label").forEach(function (el) {
        if (Number(el.dataset.parent) > newId) el.classList.add("future");
    });

    poppedIds.forEach(function (id) {
        const g = svg.querySelector('.tree-node[data-id="' + id + '"]');
        if (g) g.classList.add("step");
    });
    const created = svg.querySelector('.tree-node[data-id="' + newId + '"]');
    if (created) created.classList.add("step-new");
}
