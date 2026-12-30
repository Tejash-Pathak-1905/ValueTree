
const data = studentFiles;
const titles=['Compare versions','Trace dependencies','Schedule trials','Review results'];
let phase=0,step=[0,0,0],mode='row',budget=3,timer;
const $=id=>document.getElementById(id), rows=Object.fromEntries(Object.entries(data).map(([k,v])=>[k,Object.fromEntries(v.map(r=>[+r.id,{m:+r.study_minutes,y:+r.passed,g:r.cluster}]))]));
const {validation}=rows;
let before=rows.before,after=rows.after,ids,A,B,visits,changes,base,updated,candidates,groups,edited=null;
function fit(rs){
 wasm.reset_examples();
 for(const r of Object.values(rs))wasm.add_example(r.m,r.y);
 wasm.train();
 return Array.from({length:8},(_,i)=>wasm.decision(i));
}
function predict(t,m){let i=1;while(t[i]>0)i=2*i+Number(m>=t[i]);return Number(t[i]===-2)}
const count=(rs,t)=>rs.filter(r=>predict(t,r.m)===r.y).length,V=Object.values(validation);
function rule(t,i=1){if(t[i]<0)return t[i]===-2?'Pass':'Fail';return 'Below '+t[i]+' min: '+rule(t,i*2)+' · Otherwise: '+rule(t,i*2+1)}
function modelGraph(t){let nodes=[],edges=[],xy=[[0,0],[320,40],[163,125],[477,125],[75,210],[244,210],[396,210],[565,210]];
 function visit(i,parent){let index=nodes.length;nodes.push([...xy[i],t[i]>0?'≥ '+t[i]+' min?':rule(t,i),t[i]<0]);if(parent!==null)edges.push([parent,index]);if(t[i]>0){visit(i*2,index);visit(i*2+1,index)}}visit(1,null);return graph(nodes,edges)}
function rebuild(){
 ids=Object.keys({...before,...after}).map(Number).sort((a,b)=>a-b);
 ({A, B, visits, changes} = compareVersions(before, after));
 base=fit(before);updated=fit(after);candidates=changes.map(candidate);groups=[];
 for(const c of candidates){let g=groups.find(x=>x.name===c.g);if(g){g.ids.push(c.id);g.score=Math.max(g.score,c.score)}else groups.push({...c,name:c.g,ids:[c.id]})}
 step=[0,0,0];mode='row';budget=Math.min(3,changes.length);go(0);
 drawSheet();
 const summary = edited ? 'Your run · '+changes.map(id=>'ID '+id).join(', ') : changes.length ? 'Sample run · original versus updated data' : 'Original data · edit any row to begin';
 $('runline').textContent=summary+' · Accuracy '+count(V,base)+'/12 → '+count(V,updated)+'/12';
 $('records').innerHTML='<h3>Training records</h3>'+table(['ID','Before','After'],ids.map(id=>[id,row(before[id]),row(after[id])]))+'<h3>Validation students</h3>'+table(['ID','Minutes','Actual','Cluster'],Object.entries(validation).map(([id,r])=>[id,r.m,r.y?'Pass':'Fail',r.g]));
}
function drawSheet(){
 const options=(list,value)=>list.map(([key,name])=>'<option value="'+key+'" '+(key===value?'selected':'')+'>'+name+'</option>').join('');
 const cells=Object.entries(after).map(([id,r])=>[
   '<strong>'+id+'</strong>',
   '<input aria-label="Study minutes for student '+id+'" id="m'+id+'" type="number" min="0" max="1440" required step="1" value="'+r.m+'">',
   '<select id="y'+id+'" aria-label="Outcome for student '+id+'">'+options([[0,'Fail'],[1,'Pass']],r.y)+'</select>',
   '<select id="g'+id+'" aria-label="Cluster for student '+id+'">'+options(['foundation','transition','extended'].map(g=>[g,g]),r.g)+'</select>',
   '<span id="change'+id+'">'+(before[id]?row(before[id]):'Added')+'</span>'
 ]);
 $('grid').innerHTML=table(['Student ID','Study minutes','Outcome','Cluster','Previous version'],cells);
 $('notice').textContent='Edit a cell to compare it with the current run.';
}
function draftRow(id){
 return {m:+$('m'+id).value,y:+$('y'+id).value,g:$('g'+id).value};
}
$('edit').oninput=()=>{
 let changed=0;
 for(const id of Object.keys(after)){
   const dirty=row(draftRow(id))!==row(after[id]);
   $('m'+id).closest('tr').classList.toggle('pending',dirty);
   $('change'+id).textContent=dirty?row(after[id]):before[id]?row(before[id]):'Added';
   if(dirty)changed++;
 }
 $('notice').textContent=changed?changed+' pending row'+(changed===1?'':'s')+' · Run edits to retrain.':'Edit a cell to compare it with the current run.';
};
$('edit').onsubmit=e=>{
 e.preventDefault();
 const next=Object.fromEntries(Object.keys(after).map(id=>[id,draftRow(id)]));
 const changed=Object.keys(after).filter(id=>row(next[id])!==row(after[id]));
 if(!changed.length){$('notice').textContent='Change a cell before running the comparison.';return}
 before=after;
 after=next;
 edited=+changed[0];
 rebuild();
 $('notice').textContent=changed.length+' edited row'+(changed.length===1?'':'s')+' applied.';
 document.querySelector('nav').scrollIntoView({block:'start'});
};
$('original').onclick=()=>{edited=null;before=after=rows.before;rebuild()};
function candidate(id){let a=before[id],b=after[id],r=b||a,mag=100;if(a&&b&&a.y===b.y)mag=Math.min(100,Math.max(Math.abs(a.m-b.m),a.g===b.g?0:25));let loss=predict(base,r.m)!==r.y?100:0,group=V.filter(v=>v.g===r.g),err=group.length?Math.floor(100*(group.length-count(group,updated))/group.length):0;return {id,name:'ID '+id,g:r.g,ids:[id],score:(30*mag+50*loss+20*err)/100,mag,loss,err}}
function heapRun(){return scheduleTrials(mode==='row'?candidates:groups,budget)}
function trial(c){let rs={...after};for(const id of c.ids){if(before[id])rs[id]=before[id];else delete rs[id]}let t=fit(rs);return [t,count(V,t)]}
const graph=(nodes,edges)=>'<div class="graph"><svg viewBox="0 0 640 250" role="img" aria-label="Current structure"><defs><marker id="tip" markerWidth="7" markerHeight="6" refX="6" refY="3" orient="auto"><path d="M0 0L7 3L0 6" fill="#8aa99b"/></marker></defs>'+edges.map(([a,b])=>{let [x,y]=nodes[a],[u,v]=nodes[b];let dx=u-x,dy=v-y,k=Math.min(dx?66/Math.abs(dx):Infinity,dy?19/Math.abs(dy):Infinity);return '<line x1="'+x+'" y1="'+y+'" x2="'+(u-k*dx)+'" y2="'+(v-k*dy)+'" stroke="#8aa99b" stroke-width="2" marker-end="url(#tip)"/>'}).join('')+nodes.map(([x,y,s,on])=>'<rect x="'+(x-64)+'" y="'+(y-17)+'" width="128" height="34" rx="9" fill="'+(on?'#c8ec98':'#254539')+'" stroke="#628171"/><text x="'+x+'" y="'+(y+5)+'" text-anchor="middle" font-family="Segoe UI,sans-serif" font-size="14" fill="'+(on?'#163425':'#e0eee4')+'">'+s+'</text>').join('')+'</svg></div>';
const table=(head,body)=>'<div class="scroll"><table><thead><tr>'+head.map(x=>'<th>'+x+'</th>').join('')+'</tr></thead><tbody>'+body.map(r=>'<tr>'+r.map(x=>'<td>'+x+'</td>').join('')+'</tr>').join('')+'</tbody></table></div>';
const row=r=>r?r.m+' min · '+(r.y?'pass':'fail')+' · '+r.g:'Absent';
function stop(){clearInterval(timer);timer=null}
function render(){let states=heapRun(),s=step[phase]||0,max=[visits.length-1,changes.length?4:0,states.length-1,0][phase],body='',info='',desc='',graphic='';
document.querySelector('nav').innerHTML=titles.map((t,i)=>'<button onclick="go('+i+')" class="'+(phase===i?'active':'')+'" aria-current="'+(phase===i?'step':'false')+'">0'+(i+1)+'　'+t+'</button>').join('');
if(phase===0){let {i,lo,hi}=visits[s],same=A[i]===B[i],mid=(lo+hi)>>1,range=(l,h)=>l===h?'ID '+l:l+' – '+h;
desc='Compare the two hashes at each node. A matching pair skips the entire branch.';let nodes=[[320,52,range(lo,hi),true]],edges=[];if(lo!==hi&&!same){nodes.push([175,177,range(lo,mid),false],[465,177,range(mid+1,hi),false]);edges=[[0,1],[0,2]]}graphic=graph(nodes,edges);
body='<b>'+ (same?'Hashes match · skip this branch':lo===hi?'Changed record found':'Hashes differ · inspect both children')+'</b>';info='<h3>Comparison inspector</h3><p>Node '+i+' covers '+range(lo,hi)+'.</p><h3>Before hash</h3><code>'+A[i].toString(16)+'</code><h3>After hash</h3><code>'+B[i].toString(16)+'</code><p>1,024 fixed ID slots yield 2,047 nodes. This run visits '+visits.length+' nodes. Each training version contains 12 records.</p>';if(edited)body+='<div class="run-actions">'+changes.map(id=>'<button onclick="jumpToEdit('+id+')">Find ID '+id+' in the tree</button>').join('')+'</div>';if(lo===hi)info+='<p>Before: '+row(before[lo])+'<br>After: '+row(after[lo])+'</p>';let found=visits.slice(0,s+1).filter(v=>v.lo===v.hi&&A[v.i]!==B[v.i]);body+='<p>Changes found: '+(found.map(v=>'ID '+v.lo).join(', ')||'none yet')+'</p>'}
if(phase===1&&!changes.length){desc='The two versions match. No stages are affected.';info='Edit a training record to trace its dependencies.'}else if(phase===1){let trace=pipelineTrace(), active=trace.stages.slice(0,s+1);let names=['Training data','Prepare rows','Train model','Evaluate','Report metrics','Validation data'],pos=[[80,65],[240,65],[400,65],[400,180],[560,180],[165,180]];desc='Follow the downstream dependencies of the changed training dataset.';graphic=graph(pos.map(([x,y],i)=>[x,y,names[i],active.includes(i)]),trace.edges);body='<b>Reached '+names[s]+'</b>';if(s===2)body+='<div class="model-rules">Learned rule · '+rule(updated)+'</div>';if(s===3)body+='<p>Validation accuracy · '+count(V,base)+'/12 → '+count(V,updated)+'/12</p>';info='<h3>Dependency inspector</h3><p>'+['Training data changed, so traversal begins here.','Preparation reads the changed training rows.','Training learns up to two levels of decisions from study minutes.','Evaluation takes two inputs: the trained model and the validation data.','Reporting consumes the evaluation results.'][s]+'</p><h3>Affected stages</h3>'+active.map(i=>names[i]).join(' → ')+'<p>Validation is an independent input. An arrow points from a prerequisite to its consumer.</p>'}
if(phase===2){let st=states[s];desc='Insert candidates into a max-heap, then remove the highest priority until the trial budget is spent.';let coords=[[320,42],[165,118],[480,118],[76,203],[235,203],[405,203],[565,203]];graphic=st.h.length>7?table(["Heap position","Candidate","Priority"],st.h.map((c,i)=>[i+1,c.name,c.score.toFixed(2)])):st.h.length?graph(st.h.map((c,i)=>[...coords[i],c.name+' · '+c.score.toFixed(2),i===0]),st.h.slice(1).map((_,i)=>[i>>1,i+1])):'<div class="model-rules">'+(changes.length?(st.done.length?'All candidates have been scheduled.':'Press Step to insert the first candidate.'):'No changed records to schedule.')+'</div>';body='<b>'+st.msg+'</b><p>Scheduled: '+(st.done.map(x=>x.name).join(', ')||'none yet')+'</p>';info='<h3>Experiment settings</h3><div class="controls"><label>Unit <select id="unit"><option>row</option><option>cluster</option></select></label><label>Budget <select id="budget">'+Array.from({length:((mode==='row'?candidates:groups).length+1)},(_,i)=>'<option>'+i+'</option>').join('')+'</select></label></div><h3>Priority calculation</h3><p>30% change magnitude + 50% baseline disagreement + 20% cluster error. Smaller IDs win ties. Each cluster takes its highest member score.</p>';let top=st.h[0];if(edited)info+='<h3>Your edits</h3>'+candidates.map(c=>'<p>'+c.name+' · Priority '+c.score.toFixed(2)+'</p>').join('');if(edited&&changes.length===1&&!top)info+='<p>0.30 × '+candidates[0].mag+' + 0.50 × '+candidates[0].loss+' + 0.20 × '+candidates[0].err+' = '+candidates[0].score.toFixed(2)+'</p>';if(top&&mode==='row')info+='<h3>Heap root · '+top.name+'</h3><code>0.30 × '+top.mag+' + 0.50 × '+top.loss+' + 0.20 × '+top.err+' = '+top.score.toFixed(2)+'</code>'}
if(phase===3){
 desc='Each trial restores selected records in a fresh copy of the updated data and trains a new decision tree.';
 let baseline=count(V,base),now=count(V,updated),done=states.at(-1).done;
 const gain=n=>((n-now)*100/V.length>=0?'+':'')+((n-now)*100/V.length).toFixed(2)+' pp';
 body='<div class="metrics">'+[['Before',baseline],['After',now]].map(([name,n])=>'<div class="metric">'+name+' accuracy<b>'+(100*n/V.length).toFixed(2)+'%</b>'+n+' of '+V.length+' correct</div>').join('')+'</div><h3>Updated decision tree</h3>'+modelGraph(updated)+'<p class="tree-note">At each question, follow the left branch for No and the right branch for Yes.</p><div class="model-rules"><p><b>Before</b> '+rule(base)+'</p><p><b>After</b> '+rule(updated)+'</p></div>';
 const predictions=Object.entries(validation).map(([id,r])=>{let a=predict(base,r.m),b=predict(updated,r.m);return [id,r.m,r.y?'Pass':'Fail',a?'Pass':'Fail',a===b?(b?'Pass':'Fail'):'<span class="changed">'+(b?'Pass':'Fail')+'</span>',a===b?'Same':b===r.y?'Recovered':'New error']});
 body+='<h3>Validation predictions</h3>'+table(['ID','Minutes','Actual','Before','After','Change'],predictions)+'<h3>Independent trials</h3>'+table(['Reverted','Correct','Gain'],done.map(c=>{let [t,n]=trial(c);return [c.name,n+'/'+V.length,gain(n)]}));
 if(!done.length)body+='<p>No trials scheduled for this run.</p>';
 info='<h3>How the model learns</h3><p>Each decision splits students by study time. The tree chooses the split that reduces training mistakes the most, up to two levels. Each leaf predicts the majority outcome.</p><h3>Trial results</h3><p>Gain compares each trial with the updated model in percentage points. All models use the same 12 validation students.</p><div class="run-actions"><button onclick="go(2)">Adjust schedule</button><button onclick="document.querySelector(\'form\').scrollIntoView({block:\'center\'})">Edit another row</button></div>';
}
$('panel').innerHTML='<div class="eyebrow">'+['Merkle tree','Dependency DAG','Priority queue','Experiment harness'][phase]+'</div><h2>'+titles[phase]+'</h2><p>'+desc+'</p>'+graphic+body+(phase<3?'<div class="controls"><button id="prevOp">Back</button><button id="nextOp">Step</button><button id="auto">'+(timer?'Pause':'Play')+'</button><output>Step '+(s+1)+' / '+(max+1)+'</output></div><input id="seek" aria-label="Operation" type="range" min="0" max="'+max+'" value="'+s+'">':'');$('insight').innerHTML=info;
if(phase===0)$('insight').innerHTML+='<details><summary>Inspect dataset versions</summary>'+table(['ID','Original','Updated'],ids.map(id=>[id,row(before[id]),row(after[id])]))+'</details>';
if(phase===2){$('unit').value=mode;$('budget').value=budget;$('unit').onchange=e=>{mode=e.target.value;budget=Math.min(budget,mode==='row'?candidates.length:groups.length);go(2,true)};$('budget').onchange=e=>{budget=+e.target.value;go(2,true)}}
if(phase<3){const at=v=>{stop();step[phase]=v;render()};$('prevOp').disabled=s===0;$('nextOp').disabled=s===max;$('prevOp').onclick=()=>at(s-1);$('nextOp').onclick=()=>at(s+1);$('seek').oninput=e=>at(+e.target.value);$('auto').onclick=()=>{if(timer)stop();else{if(s===max)step[phase]=0;timer=setInterval(()=>{step[phase]++;if(step[phase]>=max)stop();render()},650)}render()}}
$('next').textContent=phase===3?'Back to comparison':'Continue to '+titles[phase+1].toLowerCase();$('next').onclick=()=>go((phase+1)%4)}
function jumpToEdit(id){step[0]=visits.findIndex(v=>v.lo===id&&v.hi===id);go(0)}
function go(i,restart=false){stop();phase=i;if(restart)step[i]=0;render()}
$('sample').onclick=$('reset').onclick=()=>{before=rows.before;after=rows.after;edited=null;rebuild()};rebuild();
