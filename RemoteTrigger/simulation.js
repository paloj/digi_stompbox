// Editor-only playback of locally supplied samples or short test hits.
let ctx,localKits={},cycleStart=0,pausedAt=0,nextPreset=null,fillJob=null,previewBeat=-1
function unlock(){
 if(!window.AudioContext)return
 ctx??=new AudioContext()
 if(ctx.state==='suspended')ctx.resume()
}
document.addEventListener('pointerdown',unlock,{passive:true})
function loadPreviewKit(data,id){
 const d=new DataView(data.buffer),eight=d.getUint32(0,true)===0x32425344
 if(!eight && d.getUint32(0,true)!==0x31425344)throw Error('Virheellinen paketti')
 let pos=32,clips=[]
 for(let i=0;i<(eight?8:5);i++){
  let n=eight?d.getUint32(4+3*i,true)&0xffffff:d.getUint32(8+4*i,true)
  if(pos+n*2>data.length)throw Error('Katkennut paketti')
  if(n&&ctx){
   let buf=ctx.createBuffer(1,n,48000),out=buf.getChannelData(0)
   for(let j=0;j<n;j++)out[j]=d.getInt16(pos+2*j,true)/32768
   clips[i]=buf
  }
  pos+=2*n
 }
 if(pos!==data.length)throw Error('Tarkista paketin koko')
 localKits[id]=clips
}
function hitSound(i){
 if(!ctx)return
 let now=ctx.currentTime,gain=ctx.createGain(),v=demo[19]*demo[13+(i>=5?1:i)]/10000
 gain.connect(ctx.destination)
 let buf=i===8?localKits[9]?.[0]:localKits[sets[demo[0]]]?.[i]
 if(buf){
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
function arrangement(){return arrangements[demo[0]]}
function quarters(){return demo[7]===11?arrangement()[7]===6?3:4:[8,9].includes(demo[7])?3:4}
function barMs(){return 60000*quarters()/demo[9]}
function due(mode,span=0){
 let now=performance.now(),bar=barMs()
 if(!playing||paused||!mode)return now
 let quantum=mode===1?bar/quarters():mode===2?bar/2:bar
 let shift=mode===3?span:0
 return cycleStart+(Math.floor((now-cycleStart+shift)/quantum)+1)*quantum-shift
}
function queueFill(key,held){
 let a=arrangement(),span=barMs()*(1<<a[1])/4
 let start=due(a[0],span)
 fillJob={key,held:held&&a[5]&&!(demo[1]&(1<<key)),start,span,hit:-1,a}
 $('event').textContent='FS'+(key+1)+' · Filli jonossa'
}
async function jump(id,start){
 let continueLoop=playing&&!paused
 stopDemo();editing=false;menu=-1
 await api('LOAD '+id)
 if(continueLoop&&demo[6]===5){playing=true;cycleStart=start;previewBeat=-1}
 await refresh()
}
function soundGrid(t,n,ms,rows){
 let step=Math.floor(t*n/ms)
 if(step<0||step===previewBeat)return
 previewBeat=step;cursor(step%n)
 if(fillJob&&performance.now()>=fillJob.start&&!fillJob.a[4])return
 rows.forEach((m,i)=>{if(m&(1<<(step%n)))hitSound(i)})
}
setInterval(()=>{
 let now=performance.now(),f=fillJob
 if(f && now>=f.start){
  let t=now-f.start
  if(t>=f.span&&!f.held){
   if(f.a[3])hitSound(4)
   $('event').textContent=f.a[3]?'Filli päättyi · Crash':'Filli päättyi'
   fillJob=null;drawPanel()
  }else{
   let k=Math.floor(t*demo[9]/15000)
   if(k!==f.hit){
    f.hit=k
    let j=k%((1<<f.a[1])*quarters())
    let voice=f.a[2]===3?8:f.a[2]===0||(f.a[2]===2&&!(j%2))?1:5+j%3
    if(voice!==8||!j)hitSound(voice)
    $('event').textContent='Filli · '+(tracks[voice]||'Oma WAV')+(f.a[4]?' + komppi':'')
    drawPanel()
   }
  }
 }
 if(nextPreset&&now>=nextPreset.at){
  let job=nextPreset;nextPreset=null;jump(job.id,job.at);return
 }
 if(startTime!==null||playing&&!paused){
  let a=arrangement()
  let n=a[7],rows=a.slice(8)
  if(demo[7]!==11){
   let [count,k,s,c]=builtins[demo[7]]
   n=count;rows=[k,s,demo[10]?0:c,demo[10]?c:0,0]
   if(demo[7]===10)rows.push(0x0400,0x2000,0x8080)
  }
  soundGrid(now-(startTime??cycleStart),n,(n===6?3:4)*60000/demo[9],rows)
 }
},12)
