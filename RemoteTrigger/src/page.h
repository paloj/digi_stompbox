#pragma once
static const char page[] PROGMEM=R"DSB(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>DigiStompBox • Settings</title>
<style>
*{box-sizing:border-box}body{margin:auto;max-width:740px;background:#101516;color:#f5f4ed;font:16px/1.45 system-ui;padding:16px}
header,nav,.row{display:flex;align-items:center;gap:8px}header{justify-content:space-between}
h1{font-size:22px;letter-spacing:-1px}h2{font-size:18px;margin:0 0 10px}
section{padding:18px;background:#1b2224;border-radius:16px;margin:14px 0}
.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}
label,small,p{font-size:14px;color:#bed0cf}button,select,input{font:inherit;color:white;border:1px solid #465356;background:#273234;border-radius:9px;padding:10px;width:100%;min-width:0;min-height:44px}
input,select{margin-top:5px;font-size:16px}button{cursor:pointer;font-weight:600}
button.primary,button[aria-selected=true]{background:#98ebc6;color:#10271f;border-color:transparent}
header button{width:auto}button:disabled{opacity:.55}nav button{font-size:14px;padding:9px 3px}
#msg{position:sticky;top:0;padding:10px;background:#101516;color:#98ebc6;z-index:2}
#pedalBar{position:sticky;top:0;z-index:3;background:#101516;padding:6px 0;border-bottom:1px solid #465356}
#pedalBar+#msg{position:static}
#pedalBar button{padding:6px 2px;font-size:13px}
#pedalBar .row{gap:4px;margin-top:5px}
#pedalBar small{color:#98ebc6}
#pedalBar label{white-space:nowrap;margin-left:auto}
#pedalBar input{width:auto;min-height:auto;accent-color:#98ebc6}
#save{margin-top:12px}progress{width:100%;accent-color:#98ebc6}
input[type=range]{accent-color:#98ebc6;padding:0}
#foot{grid-template-columns:repeat(2,minmax(0,1fr))}
#foot fieldset{margin:0;padding:12px;border:1px solid #465356;border-radius:12px;min-width:0}
#foot legend{color:#98ebc6;padding:0 6px;font-weight:bold}
#foot label{display:block;margin:6px 0}
#foot select{padding:9px 5px}
@media(max-width:570px){#foot{grid-template-columns:1fr}}
nav{display:grid;grid-template-columns:repeat(5,1fr);gap:4px}
.seq{display:grid;gap:4px;overflow:auto;padding-bottom:10px;align-items:center}
.seq button{min-height:34px;padding:0;border-radius:6px;background:#283334}
.seq .beat{border-left:2px solid #8da49e}
.seq [aria-pressed=true]{background:#8ee4be}
.seq span{font-size:12px;text-align:center;color:#b8d2cf}
.seq span:not([data-step]){position:sticky;left:0;background:#1b2224;text-align:left;line-height:34px}
.seq .now{box-shadow:inset 0 0 0 2px #ffc967;color:#ffc967}
@media(max-width:430px){nav button{font-size:11px;padding:8px 0}.row button{font-size:14px;padding:8px 3px}.grid{grid-template-columns:1fr}}
.grid[hidden]{display:none}
#rollGrid{margin:12px 0}
#assign{margin-top:14px}
#library{margin:14px 0;padding:12px;border:1px solid #465356;border-radius:10px}
#library summary{color:#98ebc6;cursor:pointer;font-weight:600}
article .grid+.row,#library .row,#library .grid{margin-top:10px}
#choose0[aria-selected=true],#choose1[aria-selected=true]{background:#98ebc6;color:#10271f}
</style>
<header><h1>DigiStompBox</h1><button id="live">Close Wi-Fi</button></header>
<nav><button>Presets</button><button>Switches</button><button>Samples</button><button>Groove</button><button>Fills</button></nav>
<div id="msg" role="status">Connecting…</div>
<main hidden>
<article>
<section><h2>Playback</h2><div class="row"><select id="slot" aria-label="Preset"></select><button id="load">Load</button></div>
<p>Save the current settings to the selected slot or load its saved preset.</p>
<label>Drum kit<select id="bank"></select></label>
<label id="alias">Kit name across all presets<input id="name" maxlength="16" placeholder="Rock"></label>
<p id="source"></p>
<div class="grid" id="sound"></div>
<div class="grid">
<p>Tempo only keeps the groove running through late taps. Assign Stop to a footswitch before playing. Auto continue retains one-tap stop.</p>
<label>Auto stop delay (s)<input id="stopDelay" type="number" min="1" max="10" value="4"></label>
<label>Count-in beats<input id="countBeats" type="number" min="1" max="16" value="4"></label>
<label>Crash on stop<select id="stopCrash"><option value="0">Off</option><option value="1">On</option></select></label>
</div>
<small>In Auto continue mode, tap to stop after the delay. The minimum delay is 2.5 tap intervals.</small></section>
<section><h2>Preset change</h2><div id="fillFields"></div><p>Set fill timing and sounds on the Fills tab.</p></section>
<section><h2>Mixer</h2><div class="grid" id="mix"></div></section>
</article>
<article hidden><section><h2>Footswitches</h2>
<p>Assignments apply to all presets. Groove tails after stop use stopped actions. A double press overrides the single action in both states. Enable it only if a 280 ms single-press delay is acceptable. Latching switches trigger on both transitions.</p>
<div id="foot" class="grid"></div></section></article>
<article hidden>
<section><h2>Preview on pedal</h2><div class="grid" id="test"></div></section>
<section><h2>SD card drum kits</h2>
<label>Destination<select id="dest"></select></label>
<p>Choose a KIT.DSB file or five core sounds and optional toms. Use PCM16 WAV files at 44.1 or 48 kHz. The browser converts them to mono. After transfer, open Presets, name the kit and save it to a preset.</p>
<p>Missing toms use synthesized sounds.</p><label>KIT.DSB<input type="file" id="kit" accept=".dsb"></label>
<details><summary>Build from WAV files</summary><div id="files"></div></details>
<p>Kits over 320 KiB require QSPI memory and CACHE.OK on the card. Keep the pedal powered during transfer.</p>
<progress id="progress" value="0" max="1"></progress><button id="upload" class="primary">Transfer to SD card</button></section>
</article>
<article hidden><section><h2>Groove presets</h2>
<div class="grid">
<label>Factory and saved grooves<select id="grooveList"></select></label>
<label>Groove name<input id="grooveName" maxlength="48" placeholder="My Rock"></label>
</div>
<div class="row"><button id="loadGroove">Load groove</button><button id="saveGroove">Save groove</button><button id="deleteGroove">Delete saved</button></div>
<details><summary>Transfer a groove</summary>
<div class="row"><button id="exportGroove">Export to file</button><button id="importGroove">Import from file</button></div>
<input hidden type="file" id="grooveFileIn" accept=".json,application/json"></details>
<p>Load a factory groove to edit a copy. Save groove stores the grid in this browser. Save preset and switches stores the edited groove with your pedal preset. The kit, tempo and foot mode stay unchanged.</p>
<h2>Groove editor</h2>
<div class="grid"><label>Grid<select id="steps"><option value="16">4/4 · 16</option><option value="12">4/4 · 12 triplets</option><option value="8">4/4 · 8</option><option value="6">3/4 · 6</option></select></label>
<label>Tempo (BPM)<input id="tempo" type="number" min="20" max="300"></label></div>
<p>Tap cells to edit. Scroll sideways to see the entire bar. Editing selects Custom groove.</p>
<div id="sequence" class="seq"></div>
<div class="row"><button id="listen" class="primary">Listen</button><button id="clear">Clear</button></div>
<p>Edits apply during playback. Save the preset to keep your changes.</p>
<button id="use">Use custom groove</button></section></article>
<article hidden><section><h2>Preset fills</h2>
<div class="row"><button id="choose0">Fill A</button><button id="choose1">Fill B</button></div>
<details id="library">
<summary>Fill presets</summary>
<p>Save a pattern and its settings in this browser. Load into either slot, then save the pedal preset to keep it on the pedal. The current kit, tempo and meter stay in use.</p>
<div class="grid">
<label>Saved fills<select id="fillList"></select></label>
<label>Fill name<input id="fillName" maxlength="48" placeholder="Rock tom roll"></label>
</div>
<div class="row"><button id="saveFill">Save fill</button><button id="loadFill">Load fill</button><button id="deleteFill">Delete</button></div>
<div class="row"><button id="exportFill">Export to file</button><button id="importFill">Import from file</button></div>
<input hidden type="file" id="fillFileIn" accept=".json,application/json">
<small>Export the active fill as JSON to transfer it to another browser. Import loads it into the active slot.</small>
</details>
<div class="grid" id="options0"></div><div class="grid" id="options1" hidden></div>
<p id="fillHint"></p><div id="rollGrid" class="seq"></div>
<div class="row"><button class="primary" id="hearFill">Listen</button><button id="copyFill"></button><button id="clearFill">Clear</button></div>
<p>Preview starts immediately. During playback, fills follow the groove timing. Scroll sideways for longer patterns.</p>
<button id="assign">While playing FS1 → A and FS2 → B</button>
<p>Applies to all presets. Paused actions stay unchanged.</p>
</section></article>
<button id="temp">Try without saving</button><button class="primary" id="save">Save preset and switches</button>
</main>
<script>
const $=id=>document.getElementById(id), msg=s=>$('msg').textContent=s
const voices=['Kick','Snare','Hi-hat','Ride','Crash']
const actions=['Disabled','Previous preset','Next preset','Play / pause','Stop','Fill A','Hi-hat ↔ ride','Volume −5','Volume +5','Tap tempo','Mute and stop',...voices,...Array.from({length:8},(_,i)=>'Preset '+(i+1)),'Fill B']
function add(parent,id,name,values){
 let label=document.createElement('label')
 label.textContent=name
 let el=document.createElement(Array.isArray(values)?'select':'input')
 el.id=id
 if(Array.isArray(values))values.forEach((v,i)=>el.add(new Option(v,i)))
 else Object.assign(el,values)
 label.append(el);$(parent).append(label)
 return el
}
actions.slice(16,24).forEach((v,i)=>$('slot').add(new Option(v,i)))
for(let i=0;i<4;i++){
 let group=document.createElement('fieldset'),title=document.createElement('legend')
 group.id='switch'+i;title.textContent='FS'+(i+1)+(i>1?' • optional':'')
 group.append(title);$('foot').append(group)
 add(group.id,'a'+i,'Paused / stopped',actions)
 add(group.id,'play'+i,'While playing',[...actions,'Same as paused'])
 add(group.id,'double'+i,'Double press (280 ms)',actions)
 add(group.id,'l'+i,'Switch type',['Momentary','Latching'])
}
;[['Play mode',['Kick','Snare','Alternating','Snare every other kick','Together','Groove']],
['Groove',['Rock','Pop','Disco','Half time','Punk','Funk','Reggae','Shuffle','6/8 Ballad','3/4 Waltz','Tom drive','Custom groove']],
['Foot mode',['Manual step','Foot follow','Auto continue','Loop start/stop','Tempo only']],['Tempo (BPM)',{type:'number',min:20,max:300}],
['Cymbal',['Hi-hat','Ride']],['Crash interval (0 = off)',{type:'number',min:0,max:64}],
['Output',['Mono','Stereo']],['Foot rate',['1/8','1/4','1/2','1/1']],['Start counter',['Off','On']]]
.forEach(([n,v],i)=>add('sound','v'+(i<7?i+6:i+13),n,v))
;[...voices,'Start counter','Master'].forEach((n,i)=>{
 let el=add('mix','v'+(13+i),n,{type:'range',min:0,max:100})
 el.oninput=()=>el.parentNode.firstChild.data=n+' · '+el.value+' %'
})
const tracks=[...voices,'Tom high','Tom mid','Tom low']
const fillFields=[
 ['Start',['Immediate','Next beat','Next half bar','End of bar','Next bar']],
 ['Length',['¼ bar','½ bar','1 bar','2 bars']],
 null, // Reserved wire field for legacy fill types.
 ['Crash at end',['No','Yes']],
 ['Backing groove',['Replace','Overlay']],
 ['Long press',['Play once','Repeat · finish bar','Repeat · cut on release']],
 ['Preset change',['Immediate','Next beat','Next half bar','—','Next bar']]
]
fillFields.forEach((field,i)=>{
 if(!field)return
 const [n,v]=field
 add(i===6?'fillFields':'options0','f'+i,n,v)
 if(i<6)add('options1','b'+i,n,v)
})
$('f6').options[3].remove()
let masks=Array(8).fill(0),startTime=null
const size=()=>+$('steps').value
const builtins=[[8, 17, 68, 255], [8, 25, 68, 255], [8, 85, 68, 170], [8, 73, 16, 255], [8, 51, 68, 255], [16, 1097, 4112, 21845], [8, 16, 16, 85], [12, 65, 520, 2925], [6, 1, 8, 63], [6, 1, 20, 63], [16, 321, 4112, 1285]]
function factoryGrid(index,ride){
 const [steps,kick,snare,cymbal]=builtins[index]
 const toms=index===10?[0x0400,0x2000,0x8080]:[0,0,0]
 return [steps,[kick,snare,ride?0:cymbal,ride?cymbal:0,0,...toms]]
}
const groovePrefix='digistompbox.groove.v1.'
let customGrid,viewingFactory=false
function listGrooves(selected){
 const list=$('grooveList')
 list.replaceChildren()
 builtins.forEach((_,i)=>list.add(new Option('Factory · '+$('v7').options[i].text,'factory:'+i)))
 list.add(new Option('Current custom grid','custom'))
 try{
  for(let key of Object.keys(localStorage).filter(k=>k.startsWith(groovePrefix)).sort())
   list.add(new Option('Saved · '+key.slice(groovePrefix.length),key))
 }catch{ /* Factory grids and file import also work without storage. */ }
 list.value=selected
}
function setGrid([steps,tracks]){
 $('steps').value=steps;masks=tracks.slice();drawGrid()
}
function resetGrooveEditor(){
 customGrid=[size(),masks.slice()]
 viewingFactory=false
 showSelectedGroove()
}
function showSelectedGroove(){
 if(!viewingFactory)customGrid=[size(),masks.slice()]
 const index=+$('v7').value
 viewingFactory=index<builtins.length
 listGrooves(viewingFactory?'factory:'+index:'custom')
 $('grooveName').value=viewingFactory?$('v7').options[index].text:''
 setGrid(viewingFactory?factoryGrid(index,+$('v10').value):customGrid)
}
$('v7').addEventListener('change',showSelectedGroove)
$('v10').addEventListener('change',()=>{if(viewingFactory)showSelectedGroove()})
function readGroove(data){
 if(data?.format!=='DSB-GROOVE-1'||typeof data.name!=='string'||!data.name.trim()||data.name.length>48||
    /[\x00-\x1f]/.test(data.name)||![6,8,12,16].includes(data.steps)||!Array.isArray(data.tracks)||
    data.tracks.length!==8||!data.tracks.every(v=>Number.isInteger(v)&&v>=0&&v<=65535))
  throw Error('Invalid groove preset')
 return data
}
function captureGroove(){
 const name=$('grooveName').value.trim()
 if(!name)throw Error('Enter a groove name first')
 return readGroove({format:'DSB-GROOVE-1',name,steps:size(),tracks:masks.slice()})
}
async function loadGroove(name,grid){
 if(!viewingFactory&&masks.some(Boolean)&&!await confirmEdit('Replace the current grid with “'+name+'”?'))return
 setGrid(grid);useGrid();$('grooveName').value=name
 msg('Loaded '+name+' · Save the pedal preset to use this version')
}
$('loadGroove').onclick=()=>run(async()=>{
 const key=$('grooveList').value
 if(key.startsWith('factory:')){
  const index=+key.slice(8)
  await loadGroove($('v7').options[index].text,factoryGrid(index,+$('v10').value))
 }else if(key==='custom')await loadGroove('Custom groove',viewingFactory?customGrid:[size(),masks])
 else{
  const data=readGroove(JSON.parse(localStorage.getItem(key)))
  await loadGroove(data.name,[data.steps,data.tracks])
 }
})
$('saveGroove').onclick=()=>run(async()=>{
 const data=captureGroove(),key=groovePrefix+data.name
 try{
  if(localStorage.getItem(key)!==null&&!await confirmEdit('Overwrite “'+data.name+'” in this browser?'))return
  localStorage.setItem(key,JSON.stringify(data))
 }catch{throw Error('Cannot save in this browser. Export to file instead.')}
 listGrooves(key);msg('Saved '+data.name+' in this browser')
})
$('deleteGroove').onclick=()=>run(async()=>{
 const key=$('grooveList').value
 if(!key.startsWith(groovePrefix))throw Error('Choose a saved groove. Factory grooves are read-only.')
 if(!await confirmEdit('Delete “'+key.slice(groovePrefix.length)+'” from this browser?'))return
 localStorage.removeItem(key);listGrooves('custom');msg('Groove deleted from this browser')
})
$('exportGroove').onclick=()=>run(()=>downloadPattern(captureGroove(),'groove'))
$('importGroove').onclick=()=>$('grooveFileIn').click()
$('grooveFileIn').onchange=()=>run(async()=>{
 const file=$('grooveFileIn').files[0]
 $('grooveFileIn').value=''
 if(!file)return
 if(file.size>8192)throw Error('Groove preset too large')
 const data=readGroove(JSON.parse(await file.text()))
 await loadGroove(data.name,[data.steps,data.tracks])
})
let patternChanged=()=>{},confirmEdit=text=>confirm(text)
function useGrid(){
 viewingFactory=false
 $('v6').value=5;$('v7').value=11
 $('v9').value=$('tempo').value
 patternChanged()
}
function drawGrid(isFill=false){
 let g=$(isFill?'rollGrid':'sequence'),n=isFill?fillSteps(fillSlot):size()
 g.replaceChildren()
 g.style.gridTemplateColumns='76px repeat('+n+',minmax(30px,1fr))'
 for(let r=-1;r<8;r++){
  let label=document.createElement('span')
  label.textContent=r<0?'Step':tracks[r];g.append(label)
  for(let i=0;i<n;i++){
   let c=document.createElement(r<0?'span':'button')
   c.dataset.step=i
   if(i%(isFill?4:n===6?2:n/4)===0)c.classList.add('beat')
   if(r<0)c.textContent=i+1
   else{
    c.setAttribute('aria-label',(isFill?'Fill '+(fillSlot?'B ':'A '):'')+tracks[r]+' '+(i+1))
    c.setAttribute('aria-pressed',isFill?!!(fillNotes[fillSlot][i]&(1<<r)):!!(masks[r]&(1<<i)))
    c.onclick=()=>{
     if(isFill){
      fillNotes[fillSlot][i]^=1<<r
      fillTypes[fillSlot]=4
      c.setAttribute('aria-pressed',!!(fillNotes[fillSlot][i]&(1<<r)))
      $('fillHint').textContent='Preset drum kit · '+n+' steps · 1/16 · '+$('v9').value+' BPM'
      patternChanged();return
     }
     masks[r]^=1<<i;c.setAttribute('aria-pressed',!!(masks[r]&(1<<i)))
     useGrid();msg('Custom groove · preview or save changes')
    }
   }
   g.append(c)
  }
 }
}
function cursor(step){
 document.querySelectorAll('#sequence [data-step]').forEach(c=>c.classList.toggle('now',+c.dataset.step===step))
}
let auditionTimer
function endListen(){
 clearInterval(fillTimer)
 document.querySelectorAll('#rollGrid .now').forEach(el=>el.classList.remove('now'))
 clearInterval(auditionTimer);startTime=null;cursor(-1)
 $('listen').textContent='Listen'
}
function beginListen(){
 endListen()
 startTime=performance.now()
 let n=size(),dt=60000/+$('tempo').value*(n===6?3:4)/n
 $('listen').textContent='Stop'
 auditionTimer=setInterval(()=>cursor(Math.floor((performance.now()-startTime)/dt)%n),30)
}
$('listen').onclick=()=>{
 if(startTime!==null)return run(async()=>{await api('QUIET');endListen();msg('Stopped')})
 useGrid();return apply(false,true)
}
$('steps').onchange=()=>{drawGrid();useGrid()}
$('tempo').oninput=()=>{$('v9').value=$('tempo').value}
$('v9').oninput=()=>{$('tempo').value=$('v9').value}
$('clear').onclick=async()=>{if(await confirmEdit('Clear groove?')){masks.fill(0);drawGrid();useGrid()}}
$('use').onclick=()=>{useGrid();msg('Custom groove selected · save to preset')}
tracks.forEach((n,i)=>{
 let b=document.createElement('button');b.textContent=n
 b.onclick=()=>run(async()=>{await api('TEST '+i);msg(n)})
 $('test').append(b);add('files','w'+i,n,{type:'file',accept:'.wav'})
})
let names=Array(8).fill('')
function kitLabel(id){
 return id? id+'. '+(names[id-1]||'K0'+id+'.DSB'):'Default · KIT.DSB / ROM'
}
function selectBank(id){
 $('bank').value=id
 $('alias').hidden=!id
 $('name').value=id?names[id-1]:''
 $('source').textContent=id?'K0'+id+'.DSB · up to 16 ASCII characters':'Use default kit'
}
function kitOptions(id){
 for(let key of ['bank','dest']){
  $(key).replaceChildren()
  for(let i=0;i<9;i++)$(key).add(new Option(kitLabel(i),i))
  $(key).value=id
 }
 selectBank(id)
}
$('bank').onchange=()=>selectBank(+$('bank').value)
let fillSlot=0,fillNotes=[Array(32).fill(0),Array(32).fill(0)],fillTimer
// Old banks stored rolls as a type. Expand them into the editable drum tracks.
function seedFill(type,length){
 return Array.from({length:32},(_,j)=>j>=length?0:type===0||type===2&&!(j%2)?2:1<<(5+j%3))
}
const fillTypes=[4,4]
function setFill(which,settings,notes){
 settings.forEach((v,i)=>{if(i!==2)option(which,i).value=v})
 let type=settings[2]
 fillTypes[which]=type===3?3:4
 fillNotes[which]=type<3?seedFill(type,fillSteps(which)):notes.slice()
}
function fillSettings(which){
 return Array.from({length:6},(_,i)=>i===2?fillTypes[which]:+option(which,i).value)
}
const option=(which,i)=>$((which?'b':'f')+i)
function fillSteps(which){
 const groove=+$('v7').value
 const beats=(groove===8||groove===9||groove===11&&size()===6)?3:4
 return beats*(1<<+option(which,1).value)
}
function showFill(which){
 fillSlot=which
 for(let k=0;k<2;k++){
  $('choose'+k).setAttribute('aria-selected',which===k)
  $('options'+k).hidden=which!==k
 }
 $('copyFill').textContent=which?'Copy A → B':'Copy B → A'
 $('loadFill').textContent='Load into '+(which?'B':'A')
 $('hearFill').textContent='Listen '+(which?'B':'A')
 const count=fillSteps(which)
 $('fillHint').textContent=(fillTypes[which]===3?'Legacy WAV · edit the grid to switch to the preset kit':'Preset drum kit')+' · '+count+' steps · 1/16 · '+$('v9').value+' BPM'
 drawGrid(true)
 patternChanged()
}
const fillPrefix='digistompbox.fill.v1.'
function readFill(data){
 const valid=(a,n,max)=>Array.isArray(a)&&a.length===n&&a.every((v,i)=>Number.isInteger(v)&&v>=0&&v<=max(i))
 if(data?.format!=='DSB-FILL-1'||typeof data.name!=='string'||!data.name.trim()||data.name.length>48||
    /[\x00-\x1f]/.test(data.name)||!valid(data.settings,6,i=>i===2?4:fillFields[i][1].length-1)||!valid(data.notes,32,()=>255))
  throw Error('Invalid fill preset')
 return data
}
function captureFill(){
 const name=$('fillName').value.trim()
 if(!name)throw Error('Enter a fill name first')
 return readFill({format:'DSB-FILL-1',name,settings:fillSettings(fillSlot),notes:fillNotes[fillSlot].slice()})
}
function listFills(selected=''){
 const list=$('fillList')
 list.replaceChildren(new Option('Choose a fill',''))
 try{
  for(let key of Object.keys(localStorage).filter(k=>k.startsWith(fillPrefix)).sort()){
   let name=key.slice(fillPrefix.length)
   list.add(new Option(name,name))
  }
  list.value=selected
 }catch{list.options[0].text='Browser storage unavailable'}
}
async function loadPattern(data){
 readFill(data)
 let slot=fillSlot?'B':'A'
 if(!await confirmEdit('Replace Fill '+slot+' with “'+data.name+'”?'))return
 setFill(fillSlot,data.settings,data.notes)
 $('fillName').value=data.name
 listFills(data.name)
 showFill(fillSlot)
 msg('Loaded '+data.name+' into Fill '+slot+' · Save the preset to keep your changes')
}
function selectedFill(){
 let name=$('fillList').value
 if(!name)throw Error('Choose a saved fill')
 return name
}
$('library').ontoggle=()=>{if($('library').open)listFills($('fillList').value)}
$('fillList').onchange=()=>$('fillName').value=$('fillList').value
$('saveFill').onclick=()=>run(async()=>{
 const data=captureFill(),key=fillPrefix+data.name
 try{
  if(localStorage.getItem(key)!==null&&!await confirmEdit('Overwrite “'+data.name+'” in this browser?'))return
  localStorage.setItem(key,JSON.stringify(data))
 }catch{throw Error('Cannot save in this browser. Export to file instead.')}
 listFills(data.name);msg('Saved '+data.name+' in this browser')
})
$('loadFill').onclick=()=>run(()=>loadPattern(JSON.parse(localStorage.getItem(fillPrefix+selectedFill()))))
$('deleteFill').onclick=()=>run(async()=>{
 const name=selectedFill()
 if(!await confirmEdit('Delete “'+name+'” from this browser?'))return
 localStorage.removeItem(fillPrefix+name);listFills();$('fillName').value=''
 msg('Deleted '+name+' from this browser')
})
function downloadPattern(data,kind){
 let a=document.createElement('a')
 a.download=data.name.replace(/[^a-z0-9_-]+/gi,'-')+'.'+kind+'.json'
 a.href=URL.createObjectURL(new Blob([JSON.stringify(data)],{type:'application/json'}))
 a.click();setTimeout(()=>URL.revokeObjectURL(a.href),5000)
}
$('exportFill').onclick=()=>run(()=>downloadPattern(captureFill(),'fill'))
$('importFill').onclick=()=>$('fillFileIn').click()
$('fillFileIn').onchange=()=>run(async()=>{
 const file=$('fillFileIn').files[0]
 $('fillFileIn').value=''
 if(!file)return
 if(file.size>8192)throw Error('Fill preset too large')
 const text=await file.text()
 let data
 try{data=JSON.parse(text)}catch{throw Error('Invalid fill preset')}
 await loadPattern(data)
})
for(let k=0;k<2;k++){
 $('choose'+k).onclick=()=>showFill(k)
 option(k,1).onchange=()=>showFill(k)
}
$('clearFill').onclick=async()=>{
 if(!await confirmEdit('Clear all steps in this fill?'))return
 fillNotes[fillSlot].fill(0);fillTypes[fillSlot]=4;showFill(fillSlot)
}
$('copyFill').onclick=async()=>{
 if(!await confirmEdit('Replace this pattern and settings with a copy of the other fill?'))return
 setFill(fillSlot,fillSettings(1-fillSlot),fillNotes[1-fillSlot])
 showFill(fillSlot)
}
$('assign').onclick=()=>{
 $('play0').value=5;$('play1').value=24;patternChanged()
 msg('While playing FS1 → A and FS2 → B. Save or try the changes.')
}
$('hearFill').onclick=()=>apply(false,fillSlot?'FILLB':'FILLA')
function beginFillPreview(which){
 let t=performance.now(),dt=15000/+$('v9').value,total=fillSteps(which)
 clearInterval(fillTimer)
 fillTimer=setInterval(()=>{
  let pos=Math.floor((performance.now()-t)/dt)
  if(pos>=total)clearInterval(fillTimer)
  document.querySelectorAll('#rollGrid [data-step]').forEach(c=>c.classList.toggle('now',which===fillSlot&&+c.dataset.step===pos))
 },25)
}

let busy=false
const tabs=[...document.querySelectorAll('nav button')]
tabs.forEach((b,i)=>b.onclick=()=>{
 tabs.forEach((t,j)=>t.setAttribute('aria-selected',i===j))
 document.querySelectorAll('article').forEach((a,j)=>a.hidden=i!==j)
 if(i===4)showFill(fillSlot)
 $('temp').hidden=$('save').hidden=i===2
})
tabs[0].click()
let requestQueue=Promise.resolve()
function api(body){
 const result=requestQueue.then(()=>sendRequest(body))
 requestQueue=result.catch(()=>{})
 return result
}
async function sendRequest(body){
 let r=await fetch('/api',{method:'POST',headers:{'X-Digi':'1','Content-Type':'text/plain'},body})
 let v=await r.text()
 if(!r.ok)throw Error(v==='KIT_BUSY'?'Kit unavailable. Check the SD card or stop playback to cache the kit.':v==='TIMEOUT'?'No UART response':'Action failed. Check the SD card, files and wiring.')
 return v
}
async function run(fn){
 if(busy)return
 busy=true
 document.querySelectorAll('button,input,select').forEach(e=>e.disabled=true)
 try{await fn()}catch(e){msg(e.message)}
 finally{busy=false;document.querySelectorAll('button,input,select').forEach(e=>e.disabled=false)}
}
const delayFields=['stopDelay','countBeats','stopCrash']
let editorLoaded=()=>{},editorApplied=()=>{}
async function refresh(){
 let v=(await api('GET')).split(' ').map(Number)
 if(v.length!==121)throw Error('Check the firmware version')
 let [id,...titles]=(await api('KITS')).split('|')
 if(titles.length!==8)throw Error('Check the KITS version')
 names=titles;kitOptions(+id)
 endListen()
 $('slot').value=v[0]
 $('f6').value=v[34]
 delayFields.forEach((key,i)=>$(key).value=v[114+i])
 $('steps').value=v[35];$('tempo').value=v[9];masks=v.slice(36,44);drawGrid()
 for(let i=0;i<4;i++){$('double'+i).value=v[117+i];$('a'+i).value=v[i+2];$('play'+i).value=v[i+24];$('l'+i).value=(v[1]>>i)&1}
 for(let i=6;i<22;i++){let el=$('v'+i);el.value=v[i<20?i:i+2];if(el.oninput)el.oninput()}
 setFill(0,v.slice(28,34),v.slice(50,82))
 setFill(1,v.slice(44,50),v.slice(82,114))
 resetGrooveEditor()
 showFill(fillSlot)
 editorLoaded(v[0])
 document.querySelector('main').hidden=false
 msg('LIVE   ·   SD '+(v[20]?'OK':'missing')+'   ·   SPI '+(v[21]?'OK':'disabled'))
}
$('load').onclick=()=>run(async()=>{await api('LOAD '+$('slot').value);await refresh()})
function editorValues(){
 let v=[+$('slot').value,0]
 for(let i=0;i<4;i++){v[1]|=+$('l'+i).value<<i;v.push(+$('a'+i).value)}
 for(let i=6;i<22;i++){let e=$('v'+i);if(!e.value||!e.checkValidity())throw Error('Check the settings');v.push(+e.value)}
 for(let i=0;i<4;i++)v.push(+$('play'+i).value)
 const [steps,tracks]=viewingFactory?customGrid:[size(),masks]
 v.push(...fillSettings(0),+$('f6').value,steps,...tracks,...fillSettings(1))
 v.push(...fillNotes[0],...fillNotes[1])
 for(let key of delayFields){
  let e=$(key)
  if(!e.value||!e.checkValidity())throw Error('Check the foot control settings')
  v.push(+e.value)
 }
 for(let i=0;i<4;i++)v.push(+$('double'+i).value)
 return v
}
function apply(persist,listen=false){return run(async()=>{
 let v=editorValues()
 if(persist&&!await confirmEdit('Overwrite preset '+(v[0]+1)+' and save switch assignments?'))return
 let id=+$('bank').value,title=$('name').value.trim()
 if(/[^ -~]|[|]/.test(title))throw Error('Use ASCII characters without vertical bars')
 msg(persist?'Saving preset… Keep the power on.':'Applying settings…')
 await api((persist?'SAVE ':'TEMP ')+v.join(' ')+' '+id+'|'+title)
 editorApplied(v[0])
 endListen()
 if(listen===true){await api('LISTEN');beginListen()}
 else if(listen){await api(listen);beginFillPreview(listen==='FILLB'?1:0)}
 if(id)names[id-1]=title
 kitOptions(id);msg(persist?'Saved to SD card':'Applied · preset and switches in RAM only')
})}
$('temp').onclick=()=>apply(false)
$('save').onclick=()=>apply(true)
$('live').onclick=()=>run(async()=>{await api('LIVE');document.querySelector('main').hidden=true;msg('LIVE · Wi-Fi closed')})
function decode(buffer){
 let d=new DataView(buffer),fmt=0,start=0,size=0
 if(d.getUint32(0)!==0x52494646||d.getUint32(8)!==0x57415645)throw Error('Invalid WAV')
 for(let i=12;i+8<=buffer.byteLength;){
  let n=d.getUint32(i+4,true),tag=d.getUint32(i)
  if(i+8+n>buffer.byteLength)throw Error('Incomplete WAV')
  if(tag===0x666d7420&&n>=16)fmt=i+8
  if(tag===0x64617461){start=i+8;size=n}
  i+=8+n+(n&1)
 }
 let c=d.getUint16(fmt+2,true),rate=d.getUint32(fmt+4,true)
 if(!fmt||!size||d.getUint16(fmt,true)!==1||d.getUint16(fmt+14,true)!==16||![1,2].includes(c)||![44100,48000].includes(rate)||size%(c*2))throw Error('Use mono or stereo PCM16 WAV at 44.1 or 48 kHz')
 let count=size/(c*2),samples=new Int16Array(Math.round(count*48000/rate))
 function at(i){let p=start+2*c*Math.min(i,count-1);return (d.getInt16(p,true)+d.getInt16(p+2*(c-1),true))/2}
 for(let i=0;i<samples.length;i++){let p=i*rate/48000,j=Math.floor(p);samples[i]=Math.round(at(j)+(p-j)*(at(j+1)-at(j)))}
 return samples
}
function pack(parts){
 let out=new Uint8Array(32+parts.reduce((n,a)=>n+a.byteLength,0)),d=new DataView(out.buffer)
 d.setUint32(0,parts.length===8?0x32425344:0x31425344,true);if(parts.length===5)d.setUint32(4,48000,true)
 let pos=32
 parts.forEach((a,i)=>{if(parts.length===8){for(let j=0;j<3;j++)out[4+3*i+j]=a.length>>>(8*j)}
 else d.setUint32(8+i*4,a.length,true)
 for(let x of a){d.setInt16(pos,x,true);pos+=2}})
 let crc=-1
 for(let i=0;i<out.length;i++)if(i<28||i>=32){crc^=out[i];for(let j=0;j<8;j++)crc=(crc>>>1)^((crc&1)?0xedb88320:0)}
 d.setUint32(28,~crc,true)
 return out
}
$('upload').onclick=()=>run(async()=>{
 let f=$('kit').files[0],parts=[]
 const max=2096928
 if(f&&f.size>max)throw Error('Kit too large')
 const toms=[5,6,7].some(i=>$('w'+i).files.length)
 for(let i=0;i<(toms?8:5);i++){
  let wav=$('w'+i).files[0]
  if(f&&wav)throw Error('Select one source only')
  if(i>=5&&!wav){parts.push(new Int16Array(0));continue}
  if(!f){if(!wav||wav.size>5000000)throw Error('Check '+tracks[i]);parts.push(decode(await wav.arrayBuffer()))}
 }
 let data=f?new Uint8Array(await f.arrayBuffer()):pack(parts)
 if(data.length>max||data.length<42)throw Error('Check kit size')
 let id=+$('dest').value
 if(!await confirmEdit('Overwrite '+kitLabel(id)+' ('+Math.ceil(data.length/1024)+' KiB)? This affects all presets using the kit.'))return
 await transfer(data,id)
})
async function transfer(data,id){
 if(startTime!==null){await api('QUIET');endListen()}
 await api('BEGIN '+id)
 try{
  for(let i=0;i<data.length;i+=4096){
   let hex=Array.from(data.subarray(i,i+4096),b=>b.toString(16).padStart(2,'0')).join('')
   await api('BLOCK '+i+' '+hex)
   $('progress').value=Math.min(1,(i+4096)/data.length)
   msg('Transferring '+Math.round($('progress').value*100)+' %')
  }
  await api('END');if(id===9){msg('Fill sound uploaded');return}selectBank(id);msg('Kit verified. Save your selection on the Presets tab.')
 }catch(e){await api('ABORT').catch(()=>{});throw e}
}
// Hardware editor only. The standalone preview uses its local audio clock.
function connectPedal(){
 const bar=document.createElement('div')
 bar.id='pedalBar'
 bar.innerHTML='<div class="row"><small id="pedalState">Connecting…</small><label><input id="autoEdit" type="checkbox" checked> Live edit</label></div><div class="row"><button id="tapPedal">Stomp</button><button id="resetPedal">Count in</button><button id="playPedal">Play</button><button id="triggerA">Fill A</button><button id="triggerB">Fill B</button><button id="stopPedal">Stop</button></div>'
 $('msg').before(bar)
 let selected=-1,previous='',timer=null,sending=false,dirty=false,polling=false,state=0
 function snapshot(){
  const v=editorValues()
  // The slot dropdown is also the Save As destination. Never edit it by accident.
  v[0]=selected
  const label=$('name').value.trim()
  if(/[^ -~]|[|]/.test(label)||label.length>16)throw Error('Use up to 16 ASCII characters for the kit name')
  return v.join(' ')+' '+$('bank').value+'|'+label
 }
 editorLoaded=editorApplied=id=>{
  clearTimeout(timer);timer=null;dirty=false;selected=id;previous=snapshot()
 }
 async function flush(){
  clearTimeout(timer);timer=null
  if(sending){await requestQueue;return flush()}
  if(!dirty||!$('autoEdit').checked||selected<0)return
  dirty=false
  const data=snapshot()
  if(data===previous)return
  sending=true
  try{
   await api('EDIT '+data)
   previous=data
   if(!dirty)msg('Live · P'+(selected+1)+' · Changes in RAM')
  }finally{sending=false}
 }
 function schedule(){
  if(selected<0||!$('autoEdit').checked)return
  dirty=true
  if(timer!==null)return
  timer=setTimeout(async()=>{
   timer=null
   try{await flush()}catch(e){msg(e.message)}
  },65)
 }
 patternChanged=schedule
 $('autoEdit').onchange=()=>{
  if($('autoEdit').checked)schedule()
  else{clearTimeout(timer);timer=null;dirty=false;msg('Live edit off · Use Try or Save to apply changes')}
 }
 document.querySelector('main').addEventListener('input',e=>{
  if(e.target.type==='range'||e.target.type==='number')schedule()
 })
 document.querySelector('main').addEventListener('change',e=>{
  if(e.target.matches('select,input[type=number],#name')&&!['slot','dest','fillList','grooveList'].includes(e.target.id))schedule()
 })
 async function status(){
  if(polling||busy||sending||selected<0||document.hidden||document.querySelector('main').hidden)return
  polling=true
  try{
   const data=(await api('STATE')).split(' ').map(Number)
   if(data.length!==9||data.some(n=>!Number.isInteger(n)))throw Error('Update the pedal firmware')
   if(busy)return
   const [id,runState,bpm,phase,steps,fill,count,pending,armed]=data
   state=runState
   let text=state===2?'Paused':count?'Count '+(count-1):armed?'Tap to stop':state?'Playing':'Stopped'
   if(pending>=0)text='Next P'+(pending+1)
   else if(fill)text='Fill '+(fill%2?'A':'B')+(fill>2?' queued':'')
   $('pedalState').textContent='P'+(id+1)+' · '+bpm+' BPM · '+text
   $('playPedal').textContent=state===2?'Resume':state?'Pause':'Play'
   $('listen').textContent=$('playPedal').textContent
   if(state===1&&phase)cursor((phase-1)%steps)
   else cursor(-1)
   if(id!==selected&&pending<0)await run(refresh)
  }catch(e){$('pedalState').textContent=e.message}
  finally{polling=false}
 }
 const control=cmd=>run(async()=>{
  if(cmd!=='QUIET'&&cmd!=='PAUSE')await flush()
  await api(cmd)
  if(cmd==='QUIET')endListen()
 })
 $('tapPedal').onclick=()=>control('STOMP')
 $('resetPedal').onclick=()=>control('COUNT')
 $('playPedal').onclick=()=>control(state?'PAUSE':'LISTEN')
 $('stopPedal').onclick=()=>control('QUIET')
 $('triggerA').onclick=()=>control('FILLA')
 $('triggerB').onclick=()=>control('FILLB')
 $('listen').onclick=()=>{if(!state)useGrid();$('playPedal').click()}
 $('hearFill').onclick=()=>run(async()=>{
  await flush();await api(fillSlot?'HEARB':'HEARA');beginFillPreview(fillSlot)
 })
 $('load').onclick=()=>run(async()=>{
  await flush()
  const id=+$('slot').value
  await api('LOAD '+id)
  if((await api('STATE')).split(' ')[7]==='-1')await refresh()
  else msg('Preset change queued')
 })
 setInterval(status,250)
}
connectPedal()
run(refresh)
</script></html>)DSB";
