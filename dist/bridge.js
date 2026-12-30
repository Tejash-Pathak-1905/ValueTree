// Adapt the browser's student records to the four C modules.
// The generated binary in runtime.js lets the demo run directly from disk.
const wasm = new WebAssembly.Instance(new WebAssembly.Module(
    Uint8Array.from(atob(compiledAlgorithms), character => character.charCodeAt(0))
)).exports;

function compareVersions(before, after) {
    const clusters = ['foundation', 'transition', 'extended'];
    for (const [version, rows] of [before, after].entries()) {
        wasm.clear_tree(version);
        for (const [id, row] of Object.entries(rows)) {
            wasm.set_leaf(version, Number(id), row.m, row.y, clusters.indexOf(row.g));
        }
        wasm.build_tree(version);
    }
    const visits = [], changes = [], hashes = [[], []];
    const count = wasm.compare_trees();
    for (let index = 0; index < count; index++) {
        const i = wasm.visited_node(index);
        const levelStart = 2 ** Math.floor(Math.log2(i));
        const width = 1024 / levelStart;
        const lo = 1 + (i - levelStart) * width;
        visits.push({i, lo, hi: lo + width - 1});
        for (const version of [0, 1]) {
            hashes[version][i] = BigInt.asUintN(64, wasm.node_hash(version, i));
        }
        if (width === 1 && hashes[0][i] !== hashes[1][i]) changes.push(lo);
    }
    return {A: hashes[0], B: hashes[1], visits, changes};
}

function pipelineTrace() {
    const count = wasm.trace_dependencies(0);
    return {
        stages: Array.from({length: count}, (_, i) => wasm.reached_stage(i)),
        edges: Array.from({length: 5}, (_, i) => [wasm.edge_stage(i, 0), wasm.edge_stage(i, 1)])
    };
}

function scheduleTrials(items, budget) {
    wasm.clear_queue();
    let size = 0;
    const done = [], states = [];
    const byId = new Map(items.map(item => [item.id, item]));
    function snapshot(msg) {
        const h = Array.from({length: size}, (_, i) => byId.get(wasm.queued_id(i)));
        states.push({h, msg, done: [...done]});
    }
    snapshot('Empty heap');
    for (const item of items) {
        wasm.enqueue(item.id, Math.round(item.score * 100));
        size++;
        snapshot('Inserted ' + item.name);
    }
    while (size > 0 && done.length < budget) {
        const item = byId.get(wasm.dequeue());
        done.push(item);
        size--;
        snapshot('Scheduled ' + item.name);
    }
    return states;
}
