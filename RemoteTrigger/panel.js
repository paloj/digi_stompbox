let menu=-1,editing=false,playing=false,hits=0,previousTap=0
let phase=0,lastFoot=null,lastEvent=-Infinity,footQuarter=0,historyMs=[]
const footOptions=Array.from({length:8},()=>({stopDelay:4,countBeats:4,stopCrash:1}))
let activeFoot={...footOptions[0]}
function footSettings(){return activeFoot}
function loadFootOptions(){
 activeFoot={...footOptions[demo[0]]}
 for(let [key,value] of Object.entries(footSettings()))$(key).value=value
}
for(let key of Object.keys(footSettings()))$(key).onchange=()=>{
 let el=$(key)
 if(el.value&&el.checkValidity())footSettings()[key]=+el.value
 loadFootOptions();drawPanel()
}
let restartReady=false,learning=false,countIn=false,taps=0,downbeat=null,armed=false
function countReady(){
 return !restartReady&&!playing&&!learning&&downbeat===null&&demo[6]===5&&demo[8]!==0&&!!demo[23]
}
function prepareCount(){
 stopDemo()
 learning=countIn=true
}
$('startCount').onclick=()=>{
 demo[6]=5;$('v6').value=5
 if(demo[8]===0){demo[8]=3;$('v8').value=3}
 menu=-1;editing=false
 prepareCount();drawPanel()
}
function resetTempo(){
 let next=(learning||downbeat!==null) ? !countIn : !!demo[23]
 stopDemo()
 if(demo[6]===5&&demo[8]!==0){learning=true;countIn=next}
 drawPanel()
}
function learnTap(now){
 if(countIn&&(footSettings().countBeats>1||!taps))hitSound(2,18)
 taps++
 let quarter=lastFoot===null?0:(now-lastFoot)*2/2**demo[22]
 lastFoot=now
 if((!countIn||taps>=footSettings().countBeats)&&quarter>=200&&quarter<=3000){
  footQuarter=quarter;historyMs=[quarter];learning=false
  downbeat=now+(countIn&&footSettings().countBeats>1?quarter:0)
  beginDownbeat(now)
 }
}
function beginDownbeat(now){
 if(downbeat===null||now<downbeat)return
 playing=true;lastEvent=lastFoot=cycleStart=downbeat;downbeat=null
 previewBeat=-1;soundGrid(now-cycleStart);drawPanel()
}
function stopFoot(){
 let crash=footSettings().stopCrash
 stopDemo(true)
 if(crash){hitSound(4);sound(1200)}
 $('event').textContent='Groove stopped'+(crash?' · Crash':'')
 drawPanel()
}
function stopReady(now){
 return playing&&demo[8]===2&&lastFoot!==null&&now-lastFoot>=Math.max(footSettings().stopDelay*1000,2.5*footPeriod())
}
function footPeriod(){return (footQuarter||60000/demo[9])*0.5*2**demo[22]}
function footExpired(now){
 return demo[8]===1&&lastFoot!==null&&now-lastFoot>=2.5*footPeriod()
}
function adjustTempo(now){
 // GrooveClock uses the last three intervals and a bounded phase correction.
 let gap=now-lastFoot,candidate=gap*2/2**demo[22]
 if(candidate<200||candidate>3000)return
 let old=footQuarter||60000/demo[9],prev=historyMs.at(-1),period=footPeriod()
 let change=(candidate-old)*(prev-old)>0&&Math.abs(candidate-prev)<=prev/8&&Math.abs(candidate-old)>=old/10
 historyMs.push(candidate)
 if(historyMs.length>3)historyMs.shift()
 let target=historyMs.length<3?candidate:[...historyMs].sort((a,b)=>a-b)[1]
 footQuarter=!prev?target:change?(candidate+prev)/2:(3*old+target)/4
 let limit=barMs()/grooveGrid()[0]/4
 cycleStart=now-(now-cycleStart)*footQuarter/old+Math.max(-limit,Math.min(limit,(gap-period)/2))
}
let paused=false,sounding=false,sampleTimer
function inPlay(){return !paused && (playing||(demo[6]!==5||demo[8]===0)&&sounding||fillJob&&performance.now()>=fillJob.start)}
function binding(i){return inPlay() && playBindings[i]!==25?playBindings[i]:demo[i+2]}
function sound(ms){
 clearTimeout(sampleTimer);sounding=true
 sampleTimer=setTimeout(()=>{sounding=false;drawPanel()},ms)
}
// A normal stop resets the bar, but GrooveClock keeps its tempo and history.
function stopDemo(keepClock=false){
 restartReady=keepClock
 if(!keepClock){footQuarter=0;historyMs=[]}
 learning=countIn=armed=false;downbeat=null;taps=0
 phase=0;lastFoot=null;lastEvent=-Infinity
 nextPreset=fillJob=null;endListen();previewBeat=-1
 clearTimeout(sampleTimer);paused=playing=sounding=false
}
function transport(){
 if(playing){
  paused=!paused;sounding=false
  if(paused){pausedAt=performance.now();nextPreset=fillJob=null}
  else {let delay=performance.now()-pausedAt;cycleStart+=delay;if(lastFoot!==null)lastFoot+=delay}
 }
 else{
  stopDemo()
  if(demo[6]!==5||demo[8]===0){demo[8]=3;$('v8').value=3}
  demo[6]=5;$('v6').value=5;playing=true;cycleStart=performance.now()
 }
 drawPanel()
}
// H743 uses the prototype menu without its analog latency test.
const fields=[['Play mode',6],['Groove',7],['Hihat / Ride',10],['Crash every',11],
 ['Foot mode',8],['Foot rate',22],['BPM',9],['Tap tempo'],['Tempo indicator','indicator'],
 ['Crash on stop','stopCrash'],['Home BACK','backAction'],['Auto stop delay','stopDelay'],
 ['Start counter',23],['Count-in beats','countBeats'],['Mixer'],['Save settings'],
 ['Input test'],['Output mode',12],['Info']]
const prefs={indicator:0,backAction:0}
const choices={indicator:['Circle','Line','Off'],backAction:['Tempo reset','None','Groove menu','Input test'],
 8:['Manual step','Foot follow','Auto continue','Loop start/stop','Tempo only'],23:['Off','On (hihat)'],stopCrash:['Off','On']}
const channels=[...voices,'Count','Master']
const pans=Array.from({length:8},()=>Array(6).fill(0))
const infoLines=['FW: v34-h7 preview','WeAct STM32H743VI','DAC: PCM5102A I2S','OLED: SH1106','Encoder: EC11 + keys','Audio: 48kHz PCM16','Samples: 5 + 3 toms']
let selection=0,mixEdit=false,draft=0,tapTime=null,gaps=0,position=0,confirms=0,backs=0,lastStrike=-Infinity
function panelField(i){return $(typeof i==='string'?i:'v'+(i>=22?i-2:i))}
function setting(i){return typeof i==='number'?demo[i]:prefs[i]??footSettings()[i]}
function labelFor(i,v){
 if(choices[i])return choices[i][v]
 if(i==='stopDelay')return v+(v===1?' second':' seconds')
 if(i==='countBeats')return v+(v===1?' beat':' beats')
 if(i===11)return v?'Every '+v+' hits':'Off'
 return panelField(i)?.options?.[v]?.text??String(v)
}
function setPanelValue(i,v){
 if(i in prefs){prefs[i]=v;return}
 let el=panelField(i);el.value=v;if(el.oninput)el.oninput()
 if(i===7){$('v6').value=5;showSelectedGroove()}
 if(i===10&&viewingFactory)showSelectedGroove()
 editLive(i===9)
}
function menuRows(){
 let title='STOMPBOX MENU',items=fields.map(f=>f[0]),index=menu
 if(editing){
  let [name,i]=fields[menu];title=name.toUpperCase();index=selection
  if(menu===7)return [title,'Tap quarter notes',demo[9]+' BPM  gaps:'+gaps,'Tap Stomp']
  if(menu===16)return [title,'Encoder pos: '+position,'OK: '+confirms+' BACK: '+backs,'Hits: '+hits]
  if(menu===18)items=infoLines
  else if(menu===14){
   let pan=pans[demo[0]],v=selection<7?demo[13+selection]:pan[selection-7]
   if(mixEdit)return [selection<7?channels[selection]:channels[selection-7]+' pan',selection<7?v+' %':v===0?'Center':(v<0?'L ':'R ')+Math.abs(v)]
   items=channels.map((c,j)=>c+' '+demo[13+j]+'%').concat(pan.map((x,j)=>channels[j]+' pan '+(x===0?'C':(x<0?'L':'R')+Math.abs(x))))
  }else{
   let el=panelField(i),min=+el?.min||0,max=choices[i]?choices[i].length-1:el.options?el.options.length-1:+el.max
   index=draft-min
   items=Array.from({length:max-min+1},(_,k)=>(k+min===setting(i)?'*':' ')+labelFor(i,k+min))
  }
 }
 let top=Math.max(0,index-4)
 return [title,...items.slice(top,top+5).map((text,j)=>(top+j===index?'> ':'  ')+text)]
}
const modes=['Kick','Snare','Kick / Snare','Kick+Snare /2','Kick+Snare','Groove']
function drawPanel(){
 let id=currentKit,title=id?id+'. '+(labels[id-1]||'K0'+id+'.DSB'):'Default'
 $('kitSource').textContent=localKits[id]?'Custom drum kit':'Project WAV samples · Missing toms use synthesized sounds'
 let bpm=footQuarter?Math.round(60000/footQuarter):demo[9]
 let hint=demo[6]===5?['Next step','Follow your taps','Auto continue',playing?'Stop loop':'Start loop','Tap tempo · FS stop'][demo[8]]:modes[demo[6]]
 if(demo[6]!==5)hint+=' · Choose Groove for foot control'
 else if(learning||countReady()){
  let counting=learning?countIn:true,total=counting?footSettings().countBeats:2
  hint=(counting?'Count-in ':'Set tempo ')+Math.min(taps,total)+'/'+total
  hint+=taps>=total?' · Tap once more in time':' · Tap Stomp'
 }
 else if(downbeat!==null)hint='Waiting for downbeat'
 else if(restartReady)hint='Restart from beat one'
 else if(armed)hint='Tap to stop'
 else if(demo[6]===5&&demo[8]===1)hint+=' · auto stop '+(2.5*footPeriod()/1000).toFixed(2)+' s'
 $('startCount').textContent=learning||downbeat!==null?'Restart':'Start count-in'
 $('hitHint').textContent=paused?'Stomp disabled while paused':'Stomp · '+hint+(learning||countReady()?'':' · '+bpm+' BPM')
 let p='P'+(demo[0]+1)
 let rows=[(p+' '+title).slice(0,20)]
 if(menu>=0)rows=menuRows()
 else if(demo[6]===5){
  let n=grooveGrid()[0],next=(demo[8]===0?phase:Math.max(0,previewBeat+1))%n+1
  let state=paused?'PAUSE':armed?'TAP TO STOP':playing?'PLAY':demo[8]===0?'STEP':'STOP'
  let status=learning?(countIn?'COUNT '+taps+'/'+footSettings().countBeats+' LEARN':'-- BPM LEARN TEMPO'):bpm+' BPM '+(downbeat!==null?'COUNT '+taps+'/'+footSettings().countBeats:state)
  rows.push(labelFor(7,demo[7])+(demo[10]?' Ride':' HH'),labelFor(8,demo[8])+' '+labelFor(22,demo[22]),status,
   'Next:'+next+'/'+n+' Crash:'+demo[11],learning||downbeat!==null?'Next count-in:'+(countIn?'ON':'OFF'):'Stop crash:'+(footSettings().stopCrash?'on':'off'))
 }else rows.push(modes[demo[6]],'K:'+(voiceEnd[0]>performance.now()?'*':'-')+' S:'+(voiceEnd[1]>performance.now()?'*':'-')+' Hits:'+hits,'Drops:0')
 $('oled').replaceChildren(...rows.map(text=>{
  let row=document.createElement('span');row.textContent=text
  if(text.startsWith('> '))row.className='selected'
  return row
 }))
 $('tft').textContent=[bpm+' BPM   '+p,'','HITS '+hits+'    RF 0','KIT DEMO  SD OK SPI OK',nextPreset?'NEXT P'+(nextPreset.id+1):fillJob?(fillJob.name.toUpperCase()+(performance.now()<fillJob.start?' QUEUED':'')):title,'DROP:0000'].join('\n')
 $('context').textContent=learning?(countIn?'COUNT-IN':'TEMPO'):downbeat!==null?'WAITING FOR DOWNBEAT':paused?'PAUSED':playing?'PLAYING · Loop':inPlay()?'PLAYING · Sample / fill':'STOPPED'
 $('transport').textContent=learning||countReady()||downbeat!==null?'Play now':paused?'Resume':playing?'Pause':'Start loop'
 if($('liveBeat'))drawLive()
 for(let i=0;i<4;i++)$('fs'+i).lastChild.textContent=actions[binding(i)]
}
function turn(delta){
 position+=delta
 if(menu<0)menu=0
 else if(!editing)menu=(menu+delta+fields.length)%fields.length
 else if(menu===14&&mixEdit){
  if(selection<7)setPanelValue(13+selection,Math.min(100,Math.max(0,demo[13+selection]+delta)))
  else {let pan=pans[demo[0]],j=selection-7;pan[j]=Math.min(100,Math.max(-100,pan[j]+delta))}
 }else if(menu===14||menu===18)selection=Math.min(menu===14?12:infoLines.length-1,Math.max(0,selection+delta))
 else if(fields[menu][1]!==undefined){
  let i=fields[menu][1],el=panelField(i)
  let max=choices[i]?choices[i].length-1:el.options?el.options.length-1:+el.max
  draft=Math.min(max,Math.max(+el?.min||0,draft+delta))
 }
 drawPanel()
}
function enterMenu(){
 selection=0;mixEdit=false;editing=true
 if(menu===7){tapTime=null;gaps=0}
 if(menu===15){menu=-1;editing=false;apply(true);return}
 draft=setting(fields[menu][1])
}
$('minus').onclick=()=>turn(-1)
$('plus').onclick=()=>turn(1)
$('ok').onclick=()=>{
 confirms++
 if(menu<0)menu=0
 else if(!editing)enterMenu()
 else if(menu===14)mixEdit=!mixEdit
 else if(menu!==16&&menu!==18){
  if(menu!==7)setPanelValue(fields[menu][1],draft)
  editing=false;menu=-1
 }
 drawPanel()
}
$('back').onclick=()=>{
 backs++
 if(mixEdit)mixEdit=false
 else if(editing){editing=false;if(menu===16)menu=-1}
 else if(menu>=0)menu=-1
 else if(prefs.backAction===0)resetTempo()
 else if(prefs.backAction>=2){menu=prefs.backAction===2?1:16;enterMenu()}
 drawPanel()
}
$('transport').onclick=transport
function stopPlayback(){stopDemo(restartReady||playing&&demo[6]===5)}
$('stopDemo').onclick=()=>{stopPlayback();drawPanel()}
voices.forEach((name,i)=>{
 let b=document.createElement('button')
 b.textContent=name;b.onclick=()=>hitSound(i)
 $('audition').append(b)
})
function stomp(now=performance.now()){
 if(editing&&menu===7){
  if(tapTime!==null&&now-tapTime>=200&&now-tapTime<=3000){setPanelValue(9,Math.round(60000/(now-tapTime)));gaps++}
  tapTime=now;drawPanel();return
 }
 lastStrike=now
 if(paused)return
 let mode=demo[8],names=[],detail=''
 if(startTime!==null)stopDemo()
 if(demo[6]!==5){
  let mask=[1,2,phase%2?2:1,phase%2?3:1,3][demo[6]]
  for(let i=0;i<2;i++)if(mask&(1<<i)){hitSound(i);names.push(voices[i])}
  phase++
 }else if(mode===0){
  detail='Step '+(phase%grooveGrid()[0]+1)+' · '
  names=playStep(phase++)
 }else{
  if(downbeat!==null||now-lastEvent<(mode===3&&!learning?200:80))return
  if(footExpired(now))stopFoot()
  if(countReady())prepareCount()
  if(learning){
   hits++;lastEvent=now;learnTap(now);drawPanel();return
  }
  if(playing&&(mode===3||stopReady(now))){
   stopFoot();detail='Groove stopped'
  }else{
   if(!playing){
    restartReady=false;playing=true;cycleStart=now;previewBeat=-1;soundGrid(0)
    detail='Groove started'
   }else{
    if(mode===4&&lastFoot!==null&&now-lastFoot>=Math.max(footSettings().stopDelay*1000,2.5*footPeriod()))historyMs=[]
    else if(lastFoot!==null)adjustTempo(now)
    detail='Tracking tempo'
   }
   lastFoot=now;armed=false
  }
  lastEvent=now
 }
 if(names.length)sound(1200)
 hits++
 $('event').textContent='Stomp '+hits+' · '+detail+(names.join(' + ')||(mode===0?'Pause':''))
 drawPanel()
}
$('hit').onpointerdown=e=>{if(e.isPrimary&&e.button===0){unlock();stomp()}}
$('hit').onclick=e=>{if(e.detail===0){unlock();stomp()}}
for(let i=0;i<4;i++){
 let b=document.createElement('button');b.id='fs'+i;b.textContent='FS'+(i+1)
 b.append(document.createElement('span'));$('pedals').append(b)
 let pressed=false,pending=null
 function press(){
  let a=binding(i),two=doubleBindings[i],now=performance.now()
  if(pending){
   clearTimeout(pending.timer)
   let first=pending;pending=null
   if(now-first.time<280)return execute(first.two)
   execute(first.one)
  }
  if(!two)return execute(a)
  pending={time:now,one:a,two,timer:setTimeout(()=>{pending=null;execute(a)},280)}
  $('event').textContent='FS'+(i+1)+' · waiting for second press'
 }
 b.onpointerdown=e=>{
  if(busy||!e.isPrimary||e.button!==0)return
  pressed=true;b.setPointerCapture(e.pointerId);press()
 }
 b.onlostpointercapture=()=>{
  pressed=false
  const f=fillJob
  if(f?.key===i&&f.held){
   const now=performance.now()
   if(f.a[5]===1&&now>f.start+f.span){
    const end=playing&&!paused&&f.a[0]?due(4):f.start+Math.ceil((now-f.start)/f.span)*f.span
    f.cycles=(end-f.start)/f.span
   }
   f.held=false
  }
 }
 b.onclick=e=>{if(e.detail===0)press()}
 const execute=a=>run(async()=>{
  $('event').textContent='FS'+(i+1)+' · '+actions[a]
  if(a===1||a===2||(a>=16&&a<24)){
   let id=a>=16?a-16:((nextPreset?.id??demo[0])+(a===1?7:1))%8
   let at=due(arrangement()[6])
   if(at<=performance.now())await jump(id,at)
   else {nextPreset={id,at};drawPanel()}
   return
  }else if(a===3)transport()
  else if(a===4&&demo[8]===4&&playing&&!paused)stopFoot()
  else if(a===4||a===10)stopPlayback()
  else if(a===5||a===24)queueFill(i,pressed,a===24?1:0)
  else if(a>=11&&a<=15){hitSound(a-11);sound(1200)}
  else if(a===6)setPanelValue(10,demo[10]^1)
  else if(a===7||a===8)setPanelValue(19,Math.max(0,Math.min(100,demo[19]+(a===7?-5:5))))
  else if(a===9){let now=Date.now(),gap=now-previousTap;if(gap>=200&&gap<=3000)setPanelValue(9,Math.round(60000/gap));previousTap=now}
  drawPanel()
 })
}
drawPanel()

setInterval(()=>{
 let now=performance.now(),q=footQuarter||60000/demo[9]
 let on=playing&&!paused?(now-cycleStart)%q<q/2:now-lastStrike<q/2
 $('beatLight').textContent=prefs.indicator===2?'':prefs.indicator===1?(on?'│':'─'):(on?'●':'○')
},50)
