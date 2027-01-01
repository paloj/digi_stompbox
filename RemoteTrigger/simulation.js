// Decode the same SD kit as the pedal once, on the first user gesture.
const voiceEnd=[0,0]
let ctx,localKits={},cycleStart=0,pausedAt=0,nextPreset=null,fillJob=null,previewBeat=-1
function unlock(){
 if(!window.AudioContext)return
 ctx??=new AudioContext()
 if(ctx.state==='suspended')ctx.resume()
 if(!localKits.project)loadPreviewKit(Uint8Array.from(atob($('projectKit').textContent),c=>c.charCodeAt(0)),'project')
}
document.addEventListener('pointerdown',unlock,{passive:true})
document.addEventListener('keydown',unlock)
function loadPreviewKit(data,id){
 const d=new DataView(data.buffer),eight=d.getUint32(0,true)===0x32425344
 if(!eight && d.getUint32(0,true)!==0x31425344)throw Error('Invalid kit')
 let pos=32,clips=[]
 for(let i=0;i<(eight?8:5);i++){
  let n=eight?d.getUint32(4+3*i,true)&0xffffff:d.getUint32(8+4*i,true)
  if(pos+n*2>data.length)throw Error('Incomplete kit')
  if(n&&ctx){
   let buf=ctx.createBuffer(1,n,48000),out=buf.getChannelData(0)
   for(let j=0;j<n;j++)out[j]=d.getInt16(pos+2*j,true)/32768
   clips[i]=buf
  }
  pos+=2*n
 }
 if(pos!==data.length)throw Error('Check kit size')
 localKits[id]=clips
}
function hitSound(i,volumeIndex=13+(i>=5?1:i)){
 if(!ctx)return
 let now=ctx.currentTime,gain=ctx.createGain(),v=demo[19]*demo[volumeIndex]/10000
 if(i<5&&demo[12]===1&&ctx.createStereoPanner){
  let pan=ctx.createStereoPanner();pan.pan.value=pans[demo[0]][i]/100;gain.connect(pan);pan.connect(ctx.destination)
 }else gain.connect(ctx.destination)
 let buf=i===8?localKits[9]?.[0]:(localKits[currentKit]||localKits.project)[i]
 if(buf){
  if(i<2){
   voiceEnd[i]=performance.now()+buf.duration*1000
   if(demo[6]!==5)setTimeout(drawPanel,buf.duration*1000+5)
  }
  let player=ctx.createBufferSource();player.buffer=buf;player.connect(gain);gain.gain.value=v*.35;player.start()
  return
 }
 if(i===8)return
 const freq=[85,200,6000,4000,3000,180,133,96][i],len=[.16,.11,.05,.22,.38,.32,.35,.4][i]
 let osc
 if(i>0&&i<5){
  osc=ctx.createBufferSource()
  osc.buffer=ctx.createBuffer(1,Math.ceil(ctx.sampleRate*len),ctx.sampleRate)
  let a=osc.buffer.getChannelData(0)
  for(let j=0;j<a.length;j++)a[j]=Math.random()*2-1
  let filter=ctx.createBiquadFilter();filter.type='highpass';filter.frequency.value=freq
  osc.connect(filter);filter.connect(gain)
 }else{
  osc=ctx.createOscillator();osc.frequency.setValueAtTime(freq*1.6,now)
  osc.frequency.exponentialRampToValueAtTime(freq*.75,now+len*.6);osc.connect(gain)
 }
 gain.gain.setValueAtTime(Math.max(.00001,.14*v),now)
 gain.gain.exponentialRampToValueAtTime(.00001,now+len)
 osc.start();osc.stop(now+len)
}
function arrangement(){return currentGrid}
function quarters(){return demo[7]===11?arrangement()[7]===6?3:4:[8,9].includes(demo[7])?3:4}
function barMs(){return quarters()*(footQuarter||60000/demo[9])}
function due(mode,span=0){
 let now=performance.now(),bar=barMs()
 if(!playing||paused||!mode)return now
 let quantum=mode===1?bar/quarters():mode===2?bar/2:bar
 let shift=mode===3?span:0
 return cycleStart+(Math.floor((now-cycleStart+shift)/quantum)+1)*quantum-shift
}
function queueFill(key,held,slot=binding(key)===24?1:0,audition=false){
 let values=arrangement(),a=slot?values.slice(16,22):values.slice(0,6)
 let notes=values.slice(22+32*slot,54+32*slot)
 let span=barMs()*(1<<a[1])/4
 let start=audition?performance.now():due(a[0],span)
 let name=slot?'Fill B':'Fill A'
 fillJob={key,slot,audition,notes,name,held:held&&a[5]&&!(demo[1]&(1<<key)),start,span,hit:-1,a}
 $('event').textContent=name+' · queued'
}
async function jump(id,start){
 let continueLoop=playing&&!paused
 stopDemo();editing=false;menu=-1
 await api('LOAD '+id)
 if(continueLoop&&demo[6]===5){playing=true;lastFoot=cycleStart=start;previewBeat=-1}
 await refresh()
}
function grooveGrid(){
 if(demo[7]===11)return [arrangement()[7],arrangement().slice(8,16)]
 return factoryGrid(demo[7],demo[10])
}
function playStep(step){
 let [n,rows]=grooveGrid(),names=[]
 cursor(step%n)
 if(fillJob&&performance.now()>=fillJob.start&&!fillJob.a[4])return []
 rows.forEach((m,i)=>{
  if((m&(1<<(step%n)))||(i===4&&demo[11]&&(step+1)%demo[11]===0)){
   hitSound(i);names.push(tracks[i])
  }
 })
 return names
}
function soundGrid(t){
 let step=Math.floor(t*grooveGrid()[0]/barMs())
 if(step<0||step<=previewBeat)return
 previewBeat=step;playStep(step);drawPanel()
}
setInterval(()=>{
 let now=performance.now(),f=fillJob
 if(f && now>=f.start){
  let t=now-f.start
  if(t>=f.span*(f.cycles||1)&&!f.held){
   if(f.a[3])hitSound(4)
   $('event').textContent=f.a[3]?'Fill finished · Crash':'Fill finished'
   document.querySelectorAll('#rollGrid .now').forEach(c=>c.classList.remove('now'))
   fillJob=null;drawPanel()
  }else{
   let k=Math.floor(t*quarters()*4/barMs())
   if(k!==f.hit){
    f.hit=k
    let j=k%((1<<f.a[1])*quarters())
    document.querySelectorAll('#rollGrid [data-step]').forEach(c=>c.classList.toggle('now',f.slot===fillSlot&&+c.dataset.step===j))
    let voice=f.a[2]===3?8:f.a[2]===0||(f.a[2]===2&&!(j%2))?1:5+j%3
    let text=tracks[voice]||'Custom WAV'
    if(f.a[2]===4){
     let names=[]
     tracks.forEach((track,i)=>{if(f.notes[j]&(1<<i)){hitSound(i);names.push(track)}})
     text=names.join(' + ')||'–'
    }else if(voice!==8||!j)hitSound(voice)
    $('event').textContent=f.name+' · '+text+(f.a[4]?' + groove':'')
    drawPanel()
   }
  }
 }
 if(nextPreset&&now>=nextPreset.at){
  let job=nextPreset;nextPreset=null;jump(job.id,job.at);return
 }
 beginDownbeat(now)
 if(playing&&!paused&&footExpired(now))stopFoot()
 if(!paused&&armed!==stopReady(now)){armed=stopReady(now);drawPanel()}
 if(startTime!==null||playing&&!paused)soundGrid(now-(startTime??cycleStart))
},12)
