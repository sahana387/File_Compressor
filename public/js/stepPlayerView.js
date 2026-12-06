// stepPlayerView.js (Person B)
// Plays back how the min-heap built the tree, one merge at a time.
//
// It is a small STATE MACHINE:
//   state = { current step index, timer (null = paused) }
//   Reset / Prev / Next / scrubber -> change `current`, then showStep()
//   Play  -> start a timer that calls next() every 800 ms
//   Pause -> stop the timer

const PLAY_SPEED_MS = 800;

const player = {
    steps: [],          // report.steps from C
    nodesById: {},      // id -> tree node, to look up freq and symbol
    current: 0,         // which step is shown
    timer: null,        // setInterval id while playing, null when paused
    svg: null,          // the tree SVG to highlight
    elements: {}        // buttons, slider and text boxes
};

// Fills nodesById by visiting every node of the tree (DFS).
function indexNodes(node, map) {
    if (node === null) return;
    map[node.id] = node;
    indexNodes(node.left, map);
    indexNodes(node.right, map);
}

// Short description of a node, e.g.  'e'(120)  or  #23(57)
function describeNode(id) {
    const node = player.nodesById[id];
    if (node.symbol !== -1) {
        return "'" + byteLabel(node.symbol) + "'(" + node.freq + ")";
    }
    return "#" + id + "(" + node.freq + ")";
}

// Builds the controls and shows the first step.
function renderStepPlayer(container, report, svg) {
    pausePlayback();

    player.steps = report.steps;
    player.nodesById = {};
    indexNodes(report.tree, player.nodesById);
    player.svg = svg;
    player.current = 0;

    container.innerHTML = "";
    if (player.steps.length === 0) {
        container.textContent = "No merges needed: the file has 0 or 1 different bytes.";
        return;
    }

    container.innerHTML =
        '<div class="step-controls">' +
        '  <button id="step-reset">⏮ Reset</button>' +
        '  <button id="step-prev">◀ Prev</button>' +
        '  <button id="step-play">▶ Play</button>' +
        '  <button id="step-next">Next ▶</button>' +
        '  <input type="range" id="step-range" min="0" value="0">' +
        '</div>' +
        '<div class="step-info" id="step-info"></div>' +
        '<div class="hint">Heap after this step (array order, smallest at the front):</div>' +
        '<div class="heap-list" id="step-heap"></div>';

    const el = player.elements;
    el.reset = document.getElementById("step-reset");
    el.prev = document.getElementById("step-prev");
    el.play = document.getElementById("step-play");
    el.next = document.getElementById("step-next");
    el.range = document.getElementById("step-range");
    el.info = document.getElementById("step-info");
    el.heap = document.getElementById("step-heap");

    el.range.max = player.steps.length - 1;

    el.reset.addEventListener("click", function () { pausePlayback(); showStep(0); });
    el.prev.addEventListener("click", function () { pausePlayback(); showStep(player.current - 1); });
    el.next.addEventListener("click", function () { pausePlayback(); showStep(player.current + 1); });
    el.range.addEventListener("input", function () { pausePlayback(); showStep(Number(el.range.value)); });
    el.play.addEventListener("click", function () {
        if (player.timer === null) startPlayback(); else pausePlayback();
    });

    showStep(0);
}

// Shows step number i (0-based). Out-of-range values are clamped.
function showStep(i) {
    const last = player.steps.length - 1;
    i = Math.max(0, Math.min(i, last));
    player.current = i;

    const step = player.steps[i];
    const el = player.elements;

    el.range.value = i;
    el.prev.disabled = (i === 0);
    el.next.disabled = (i === last);

    el.info.textContent =
        "Step " + (i + 1) + " of " + player.steps.length + ": pop " +
        describeNode(step.left) + " and " + describeNode(step.right) +
        " → push new node " + describeNode(step.merged) +
        (i === last ? "  (this is the root, tree finished)" : "");

    // Heap contents after this merge.
    el.heap.innerHTML = "";
    step.heap.forEach(function (id) {
        const chip = document.createElement("span");
        chip.className = "heap-item" + (id === step.merged ? " new" : "");
        chip.textContent = describeNode(id);
        el.heap.appendChild(chip);
    });

    highlightStep(player.svg, [step.left, step.right], step.merged);
}

function startPlayback() {
    // Pressing Play at the end starts again from the beginning.
    if (player.current === player.steps.length - 1) showStep(0);

    player.elements.play.textContent = "⏸ Pause";
    player.timer = setInterval(function () {
        if (player.current >= player.steps.length - 1) {
            pausePlayback();
        } else {
            showStep(player.current + 1);
        }
    }, PLAY_SPEED_MS);
}

function pausePlayback() {
    if (player.timer !== null) {
        clearInterval(player.timer);
        player.timer = null;
    }
    if (player.elements.play) player.elements.play.textContent = "▶ Play";
}
