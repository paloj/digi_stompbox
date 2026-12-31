let menu=-1,editing=false,playing=false,hits=0,previousTap=0
let paused=false,sounding=false,sampleTimer
function inPlay(){return !paused && (playing||sounding||fillJob&&performance.now()>=fillJob.start)}
function binding(i){return inPlay() && playBindings[i]!==24?playBindings[i]:demo[i+2]}
function sound(ms){
 clearTimeout(sampleTimer);sounding=true
 sampleTimer=setTimeout(()=>{sounding=false;drawPanel()},ms)
}
function stopDemo(){
 nextPreset=fillJob=null;endListen();previewBeat=-1
 clearTimeout(sampleTimer);paused=playing=sounding=false
}
function transport(){
 if(playing){
  paused=!paused;sounding=false
  if(paused){pausedAt=performance.now();nextPreset=fillJob=null}
  else cycleStart+=performance.now()-pausedAt
 }
 else{demo[6]=5;demo[8]=3;playing=true;paused=false;cycleStart=performance.now();previewBeat=-1}
 drawPanel()
}
const fields=[['Play mode',6],['Groove',7],['Hihat / Ride',10],['Crash every',11],['Foot mode',8],['Foot rate',22],['BPM',9],['Master',19],['Output mode',12]]
const modes=['Kick','Snare','Kick / Snare','Kick+Snare /2','Kick+Snare','Groove']
function displayValue(i){
 const el=$('v'+(i===22?20:i))
 return el?.options?el.options[demo[i]].text:demo[i]
}
function drawPanel(){
 let id=sets[demo[0]],title=id?id+'. '+(labels[id-1]||'K0'+id+'.DSB'):'Default'
 let p='P'+(demo[0]+1)
 let rows=[(p+' '+title).slice(0,20),'────────────────────']
 if(menu>=0){
  rows=['STOMPBOX MENU','────────────────────']
  if(editing)rows.push(fields[menu][0],'< '+displayValue(fields[menu][1])+' >')
  else {
   let start=Math.min(Math.max(menu-1,0),fields.length-4)
   fields.slice(start,start+4).forEach(([name],i)=>rows.push((i+start===menu?'> ':'  ')+name))
  }
 }else if(demo[6]===5)rows.push(displayValue(7)+(demo[10]?' Ride':' HH'),displayValue(8)+' '+displayValue(22),demo[9]+' BPM '+(paused?'PAUSE':playing?'PLAY':'STOP'),'Crash: '+demo[11])
 else rows.push(modes[demo[6]],'K:- S:- Hits:'+hits,'Drops:0')
 $('oled').textContent=rows.join('\n')
 $('tft').textContent=[demo[9]+' BPM   '+p,'','HITS '+hits+'    RF 0','KIT DEMO  SD OK SPI OK',nextPreset?'NEXT P'+(nextPreset.id+1):fillJob?(performance.now()<fillJob.start?'FILL QUEUED':'FILL'):title,'DROP:0000'].join('\n')
 $('context').textContent=paused?'TAUKO':playing?'SOITTO · Loop':inPlay()?'SOITTO · Sample / filli':'PYSÄYTETTY'
 $('transport').textContent=paused?'Jatka':playing?'Tauko':'Käynnistä loop'
 for(let i=0;i<4;i++)$('fs'+i).lastChild.textContent=actions[binding(i)]
}
function turn(delta){
 if(menu<0)menu=0
 else if(!editing)menu=(menu+delta+fields.length)%fields.length
 else{
  let i=fields[menu][1],el=$('v'+(i===22?20:i))
  demo[i]=Math.min(el.options?el.options.length-1:+el.max,Math.max(+el.min||0,demo[i]+delta))
 }
 drawPanel()
}
$('minus').onclick=()=>turn(-1)
$('plus').onclick=()=>turn(1)
$('ok').onclick=()=>{if(menu<0)menu=0;else editing=!editing;drawPanel()}
$('back').onclick=()=>{if(editing)editing=false;else menu=-1;drawPanel()}
$('transport').onclick=transport
$('stopDemo').onclick=()=>{stopDemo();drawPanel()}
$('hit').onclick=()=>{if(!paused){hits++;sound(1200);drawPanel()}}
for(let i=0;i<4;i++){
 let b=document.createElement('button');b.id='fs'+i;b.textContent='FS'+(i+1)
 b.append(document.createElement('span'));$('pedals').append(b)
 let pressed=false
 b.onpointerdown=e=>{
  if(binding(i)!==5||busy)return
  pressed=true;b.setPointerCapture(e.pointerId);queueFill(i,true);drawPanel()
 }
 b.onlostpointercapture=()=>{if(fillJob?.key===i)fillJob.held=false}
 b.onclick=()=>run(async()=>{
  if(pressed){pressed=false;return}
  let a=binding(i)
  $('event').textContent='FS'+(i+1)+' · '+actions[a]
  if(a===1||a===2||a>=16){
   let id=a>=16?a-16:((nextPreset?.id??demo[0])+(a===1?7:1))%8
   let at=due(arrangement()[6])
   if(at<=performance.now())await jump(id,at)
   else {nextPreset={id,at};drawPanel()}
   return
  }else if(a===3)transport()
  else if(a===4||a===10)stopDemo()
  else if(a===5)queueFill(i,false)
  else if(a>=11&&a<=15){hitSound(a-11);sound(1200)}
  else if(a===6)demo[10]^=1
  else if(a===7||a===8)demo[19]=Math.max(0,Math.min(100,demo[19]+(a===7?-5:5)))
  else if(a===9){let now=Date.now(),gap=now-previousTap;if(gap>=200&&gap<=3000)demo[9]=Math.round(60000/gap);previousTap=now}
  drawPanel()
 })
}
drawPanel()
