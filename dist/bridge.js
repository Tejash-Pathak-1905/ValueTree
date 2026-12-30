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

function fit(rs){
 wasm.reset_examples();
 for(const r of Object.values(rs))wasm.add_example(r.m,r.y);
 wasm.train();
 return Array.from({length:8},(_,i)=>wasm.decision(i));
}
function predict(t,m){let i=1;while(t[i]>0)i=2*i+Number(m>=t[i]);return Number(t[i]===-2)}

function candidate(id,before,after,base,updated,validation){
    const a=before[id], b=after[id], r=b||a;
    let mag=100;
    if(a && b && a.y===b.y){
        mag=Math.min(100,Math.max(Math.abs(a.m-b.m),a.g===b.g?0:25));
    }
    const loss=predict(base,r.m)!==r.y?100:0;
    const group=validation.filter(v=>v.g===r.g);
    const errors=group.filter(v=>predict(updated,v.m)!==v.y).length;
    const err=group.length?Math.floor(100*errors/group.length):0;
    const score=(30*mag+50*loss+20*err)/100;
    return {id,name:'ID '+id,g:r.g,ids:[id],score,mag,loss,err,errors,total:group.length};
}

function priorityExplanation(c){
    return '<div class="score-detail"><strong>How ID '+c.id+' gets its priority</strong>'+
      '<p>Change magnitude · '+c.mag+' / 100. A label flip, addition or removal scores 100. Other edits use the minute difference capped at 100, with a minimum of 25 for a cluster move.</p>'+
      '<p>Baseline disagreement · '+c.loss+' / 100. The original model '+(c.loss?'disagrees':'agrees')+' with the candidate label.</p>'+
      '<p>Cluster error · '+c.err+' / 100. The updated model misses '+c.errors+' of '+c.total+' validation students in '+c.g+'. The percentage rounds down.</p>'+
      '<code>0.30 × '+c.mag+' + 0.50 × '+c.loss+' + 0.20 × '+c.err+' = <b>'+c.score.toFixed(2)+'</b></code></div>';
}
