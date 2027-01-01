// Simulator only. Keep the playing arrangement separate from saved preset slots.
const liveBar=document.createElement('div')
liveBar.id='liveBar'
liveBar.innerHTML='<small id="liveBeat"></small><button id="livePause">Pause</button><button id="liveA">Fill A</button><button id="liveB">Fill B</button><button id="liveStop">Stop</button>'
$('msg').before(liveBar)
function drawLive(){
 liveBar.hidden=!playing
 $('livePause').textContent=paused?'Resume':'Pause'
 $('listen').textContent=playing?(paused?'Resume':'Pause'):'Listen'
 const n=grooveGrid()[0]
 const beat=1+Math.floor(Math.max(0,previewBeat)%n*quarters()/n)
 $('liveBeat').textContent=(paused?'Paused':'Live')+' · '+Math.round(60000*quarters()/barMs())+' BPM · '+beat+'/'+quarters()
 for(let i=0;i<2;i++)$(i?'liveB':'liveA').setAttribute('aria-pressed',fillJob?.slot===i)
}
function syncEditor(values,kit,tempoEdited=false){
 const now=paused?pausedAt:performance.now()
 const oldBar=barMs(),oldSteps=grooveGrid()[0],oldMode=demo[8]
 const tempoChanged=tempoEdited||demo[9]!==values[9]
 // Switching to a single-hit instrument or manual stepping ends automatic playback.
 if(playing&&(values[6]!==5||values[8]===0))stopDemo()
 if(tempoChanged){footQuarter=0;historyMs=[]}
 if(playing&&oldMode!==values[8])lastFoot=now
 demo=[demo[0],...values.slice(1,20),1,1,...values.slice(20,22)]
 doubleBindings=values.slice(115,119)
 playBindings=values.slice(22,26)
 currentGrid=values.slice(26,112)
 currentKit=kit
 delayFields.forEach((key,i)=>activeFoot[key]=values[112+i])
 const bar=barMs(),steps=grooveGrid()[0]
 // Preserve fractional bar position. A different subdivision must not replay
 // the current hit or wait for the old step counter to catch up.
 if(playing&&(oldBar!==bar||oldSteps!==steps)){
  const bars=(now-cycleStart)/oldBar
  cycleStart=now-bars*bar
  if(oldSteps!==steps)previewBeat=Math.floor(bars*steps)
  if(nextPreset)nextPreset.at=now+(nextPreset.at-now)*bar/oldBar
 }
 if(fillJob){
  const f=fillJob,offset=f.slot?16:0,first=22+32*f.slot
  const settings=currentGrid.slice(offset,offset+6)
  const span=bar*(1<<settings[1])/4
  if(f.start>now&&!f.audition&&(settings[0]!==f.a[0]||span!==f.span))
   f.start=due(settings[0],span)
  else if(oldBar!==bar)f.start=now+(f.start-now)*bar/oldBar
  f.a=settings;f.notes=currentGrid.slice(first,first+32);f.span=span
  if(!settings[5])f.held=false
 }
 drawPanel()
}
function editLive(tempoEdited=false){
 if(document.querySelector('main').hidden)return
 let values
 try{values=editorValues()}catch{return} // A number field is still being typed.
 syncEditor(values,+$('bank').value,tempoEdited)
}
patternChanged=()=>editLive()
document.querySelector('main').addEventListener('input',e=>{
 if(e.target.type==='range'||e.target.type==='number')editLive(['tempo','v9'].includes(e.target.id))
})
document.querySelector('main').addEventListener('change',e=>{
 if(e.target.matches('select,input[type=number]')&&!['slot','dest','fillList','grooveList'].includes(e.target.id))
  editLive()
})
$('livePause').onclick=transport
$('liveStop').onclick=$('stopDemo').onclick
for(let slot=0;slot<2;slot++){
 $(slot?'liveB':'liveA').onclick=()=>{queueFill(4,false,slot);drawPanel()}
}
// One transport for Stomp, the panel and both editors.
$('listen').onclick=()=>{
 if(!playing){useGrid();editLive()}
 transport()
}
$('hearFill').onclick=()=>{editLive();queueFill(4,false,fillSlot,true);drawPanel()}
$('load').onclick=()=>run(()=>jump(+$('slot').value,performance.now()))
drawLive()

// Native confirm() blocks the browser timer. Keep the clock running while
// the player decides whether to replace an edited pattern.
confirmEdit=text=>{
 if(!playing||paused)return confirm(text)
 return new Promise(resolve=>{
  const box=document.createElement('dialog')
  box.innerHTML='<form method="dialog"><p></p><div class="row"><button value="cancel">Cancel</button><button class="primary" value="ok">Confirm</button></div></form>'
  box.querySelector('p').textContent=text
  box.onclose=()=>{box.remove();resolve(box.returnValue==='ok')}
  document.body.append(box)
  box.showModal()
 })
}
