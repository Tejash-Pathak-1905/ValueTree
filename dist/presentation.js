// Read the three worksheets of a small, unencrypted Excel demo workbook.
async function readWorkbook(file) {
  if (file.size > 2_000_000) throw Error('Choose a demonstration workbook under 2 MB.');
  const bytes = new Uint8Array(await file.arrayBuffer()), view = new DataView(bytes.buffer);
  const u16 = p => view.getUint16(p,true), u32 = p => view.getUint32(p,true);
  const decoder = new TextDecoder(), entries = new Map();
  let end = bytes.length-22;
  while(end>=0 && u32(end)!==0x06054b50) end--;
  if(end<0) throw Error('Choose a valid .xlsx workbook.');
  let p=u32(end+16);
  for(let i=0;i<u16(end+10);i++){
    if(u32(p)!==0x02014b50) throw Error('Invalid workbook directory.');
    const name=decoder.decode(bytes.slice(p+46,p+46+u16(p+28)));
    entries.set(name,{method:u16(p+10),size:u32(p+20),unpacked:u32(p+24),loc:u32(p+42)});
    p+=46+u16(p+28)+u16(p+30)+u16(p+32);
  }
  async function xml(name){
    const e=entries.get(name);
    if(!e || e.unpacked>2_000_000) throw Error('Missing or oversized sheet in workbook.');
    const start=e.loc+30+u16(e.loc+26)+u16(e.loc+28);
    const part=bytes.slice(start,start+e.size);
    let text;
    if(e.method===0) text=decoder.decode(part);
    else if(e.method===8) text=await new Response(new Blob([part]).stream().pipeThrough(new DecompressionStream('deflate-raw'))).text();
    else throw Error('Unsupported Excel compression.');
    const doc=new DOMParser().parseFromString(text,'application/xml');
    if(doc.querySelector('parsererror')) throw Error('Invalid Excel worksheet.');
    return doc;
  }
  const elements=(root,name)=>Array.from(root.getElementsByTagNameNS('*',name));
  const wb=await xml('xl/workbook.xml'),rels=await xml('xl/_rels/workbook.xml.rels');
  const strings=entries.has('xl/sharedStrings.xml')?elements(await xml('xl/sharedStrings.xml'),'si').map(si=>elements(si,'t').map(t=>t.textContent).join('')):[];
  const result={};
  for(const name of ['Original','Updated','Validation']){
    const sheet=elements(wb,'sheet').find(el=>el.getAttribute('name')===name);
    if(!sheet) throw Error('Workbook needs Original, Updated and Validation sheets.');
    const rel=elements(rels,'Relationship').find(el=>el.getAttribute('Id')===sheet.getAttribute('r:id'));
    const path=new URL(rel.getAttribute('Target'),'https://workbook.local/xl/workbook.xml').pathname.slice(1);
    const rows=elements(await xml(path),'row').map(row=>{
      const values=[];
      for(const cell of elements(row,'c')){
        const col=/^([A-D])\d+$/.exec(cell.getAttribute('r'));
        if(!col)continue;
        let value=elements(cell,'v')[0]?.textContent??'';
        if(cell.getAttribute('t')==='s') value=strings[Number(value)];
        if(cell.getAttribute('t')==='inlineStr') value=elements(cell,'t').map(t=>t.textContent).join('');
        values[col[1].charCodeAt(0)-65]=value;
      }
      return values;
    }).filter(row=>row.some(x=>x!==''&&x!=null));
    if(rows.shift()?.join(',')!=='id,study_minutes,passed,cluster'||!rows.length||rows.length>1024)throw Error(name+' needs the four template headers and 1–1024 data rows.');
    const seen=new Set();
    result[name]=rows.map(([id,m,y,g])=>{
      if(!/^\d+$/.test(id)||+id<1||+id>1024||seen.has(+id)||!/^\d+$/.test(m)||+m>1440||!/^([01])$/.test(y)||!g)throw Error('Check IDs, minutes, labels and cluster names on '+name+'.');
      seen.add(+id);return {id,study_minutes:m,passed:y,cluster:g};
    });
  }
  return result;
}

(()=>{
const get=id=>document.getElementById(id);
let input,original,updated,token=0;
const outcome=x=>Number(x)===1?'Pass':'Fail';
function run(rows, validation=input.Validation){
  wasm.reset_examples();
  rows.forEach(r=>wasm.add_example(+r.study_minutes,+r.passed));
  wasm.train();
  return validation.map(r=>{
    let i=1;
    while(wasm.decision(i)>0)i=2*i+Number(+r.study_minutes>=wasm.decision(i));
    return Number(wasm.decision(i)===-2);
  });
}
function compareExamples(){
  const validation=studentFiles.validation;
  const baseline=run(studentFiles.before,validation);
  const correct=answers=>answers.filter((y,i)=>y===+validation[i].passed).length;
  const total=validation.length;
  const result=cases.map((demo,index)=>{
    const predictions=run(demo.after,validation);
    const changed=validation.filter((r,i)=>predictions[i]!==baseline[i]);
    const ids=changed.map(r=>r.id).join(', ');
    const accuracy=correct(predictions);
    return ['<button data-example="'+index+'">'+demo.name+'</button>',
      correct(baseline)+'/'+total,accuracy+'/'+total+' ('+(100*accuracy/total).toFixed(2)+'%)',
      changed.length,ids||'None'];
  });
  get('comparison').innerHTML=table(['Dataset','Original correct','Updated accuracy','Changed decisions','Validation IDs'],result)
    +'<p>Select a dataset name to see every prediction beside the actual outcome.</p>';
  get('comparison').querySelectorAll('button').forEach(button=>button.onclick=()=>{
    get('example').value=button.dataset.example;
    loadCase();
    original=run(input.Original);
    updated=run(input.Updated);
    render();
    get('detail').scrollIntoView({block:'start'});
  });
}
get('runAll').onclick=compareExamples;
document.querySelector('.problem .cta').onclick=compareExamples;
function showSheets(){
  const sheets=[input.Original,input.Updated].map(rows=>new Map(rows.map(r=>[Number(r.id),r])));
  const ids=[...new Set(sheets.flatMap(sheet=>[...sheet.keys()]))].sort((a,b)=>a-b);
  const escapeText=value=>String(value).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;');
  const columns=['study_minutes','passed','cluster'];
  const body=ids.map(id=>{
    const [a,b]=sheets.map(sheet=>sheet.get(id));
    const cells=[a,b].map((row,side)=>{
      if(!row)return '<td colspan="3" class="missing">'+(side?'Removed':'Added')+'</td>';
      const other=side?a:b;
      return columns.map(key=>{
        const changed=!other||row[key]!==other[key];
        const value=key==='passed'?outcome(row[key]):escapeText(row[key]);
        return '<td'+(changed?' class="edited-cell"':'')+'>'+value+'</td>';
      }).join('');
    });
    return '<tr><th scope="row">'+id+'</th>'+cells.join('')+'</tr>';
  }).join('');
  const headings='<th>Minutes</th><th>Outcome</th><th>Cluster</th>';
  get('training').innerHTML='<div class="sheet-scroll"><table><thead><tr><th rowspan="2">ID</th><th colspan="3">Original · '+input.Original.length+' rows</th><th colspan="3">Updated · '+input.Updated.length+' rows</th></tr><tr>'+headings+headings+'</tr></thead><tbody>'+body+'</tbody></table></div><p>Highlighted cells show the edits. Each row aligns the same student ID across both sheets.</p>';
}
function render(){
  const score=answers=>answers.filter((y,i)=>y===+input.Validation[i].passed).length;
  const total=input.Validation.length;
  get('scores').textContent=original?'Original: '+score(original)+'/'+total+(updated?'  →  Updated: '+score(updated)+'/'+total+'  ('+((score(updated)-score(original))*100/total).toFixed(2)+' percentage points)':''):'Ready to train on '+input.Original.length+' original records.';
  get('predictions').innerHTML=original?table(['Student','Minutes','Actual','Original prediction','Updated prediction'],input.Validation.map((r,i)=>[Number(r.id),Number(r.study_minutes),outcome(r.passed),original?outcome(original[i]):'—',updated?outcome(updated[i])+(updated[i]===+r.passed?' ✓':' ×'):'—'])):'';
  get('second').disabled=!original;
  if(updated){
    const lines=get('predictions').querySelectorAll('tbody tr');
    lines.forEach((line,i)=>line.classList.toggle('changed-prediction',original[i]!==updated[i]));
    const differences=updated.filter((y,i)=>y!==original[i]).length;
    get('scores').textContent+=' · '+differences+' changed prediction'+(differences===1?'':'s');
  }
}
function table(labels,rows){return '<div class="sheet-scroll"><table><thead><tr>'+labels.map(s=>'<th>'+s+'</th>').join('')+'</tr></thead><tbody>'+rows.map(row=>'<tr>'+row.map(c=>'<td>'+c+'</td>').join('')+'</tr>').join('')+'</tbody></table></div>'}
function loadCase(){
 token++;const c=cases[+get('example').value];input={Original:studentFiles.before,Updated:c.after,Validation:studentFiles.validation};original=updated=null;
 get('download').href='datasets/'+c.file+'.xlsx';get('download').hidden=false;get('caseNote').textContent=c.note;get('upload').value='';showSheets();render();
}
get('example').innerHTML=cases.map((c,i)=>'<option value="'+i+'">'+c.name+'</option>').join('');
get('example').onchange=loadCase;get('first').onclick=()=>{original=run(input.Original);updated=null;render()};get('second').onclick=()=>{updated=run(input.Updated);render()};
get('upload').onchange=async e=>{
 const file=e.target.files[0];if(!file)return;
 const ticket=++token;
 try{const parsed=await readWorkbook(file);if(ticket!==token)return;input=parsed;original=updated=null;get('example').selectedIndex=-1;get('download').hidden=true;get('caseNote').textContent='Loaded '+file.name+' · '+input.Original.length+' original and '+input.Updated.length+' updated records.';showSheets();render()}
 catch(err){if(ticket===token)get('caseNote').textContent='Could not load workbook. '+err.message+' The previous dataset is still selected.'}
};
loadCase();
})();