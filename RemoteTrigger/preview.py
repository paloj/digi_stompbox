"""Generate a standalone, offline editor demo from the actual ESP32 page."""
from pathlib import Path
import re, json, base64, sys
base = Path(__file__).resolve().parent
sys.path.insert(0, str(base.parent/'Prototype_2_STM32F405/audio_latency/scripts'))
from make_kit import encode
kit = base64.b64encode(encode(base.parent/'audiofiles')).decode('ascii')
html = (base/'src/page.h').read_text(encoding='utf8').split('R"DSB(')[1].split(')DSB"')[0]
html = html.replace('<nav>', '<p>ESIKATSELU · Ei laiteyhteyttä. Asetukset säilyvät sivun sulkemiseen asti. Siirto lataa paketin tietokoneelle.</p><nav>')
html = html.replace('Koekuuntele pedaalista', 'Koekuuntele simulaattorissa')
html = html.replace('Sulje Wi-Fi','Aloita alusta').replace('Siirrä SD-kortille','Lataa KIT.DSB')
html = html.replace('SETUP   ·   SD ', 'DEMO   ·   SD ').replace('Setti tarkistettu. Tallenna valinta Presets-sivulla.', 'KIT.DSB luotu paikallisesti.')
html = html.replace("msg('Tallennettu SD-kortille')","msg('Tallennettu esikatseluun')").replace("persist?'Tallennettu SD-kortille'", "persist?'Tallennettu esikatseluun'")
html = html[:html.index('async function api')] + """
let demo=[0,0,1,2,0,0,2,0,3,120,0,0,0,100,100,100,100,100,100,85,1,1,1,0]
let presets=Array.from({length:8},(_,i)=>[Math.min(5,i),Math.max(0,i-5),...demo.slice(8)])
let arrangements=Array.from({length:8},()=>[3,0,0,1,0,0,4,16,0,0,0,0,0,0,0,0,3,0,1,1,0,0,...Array(64).fill(0)])
let target=0
let sets=[1,5,0,0,0,0,0,0],labels=['Rock','','','',"80's Pop",'','','']
let playBindings=[5,24,25,25],blocks=[]
async function api(body){
 let [cmd,...args]=body.split(' '),n=args.map(Number)
 if(cmd==='KITS')return [sets[demo[0]],...labels].join('|')
 if(cmd==='GET')return [...demo,...playBindings,...arrangements[demo[0]],...delayFields.map(key=>footSettings()[key])].join(' ')
 if(cmd==='FILLA'||cmd==='FILLB'){stopDemo();queueFill(4,false,cmd==='FILLB'?1:0,true)}
 if(cmd==='TEST')hitSound(n[0])
 if(cmd==='LISTEN')previewBeat=-1
 if(cmd==='LIVE')location.reload()
 if(cmd==='LOAD'){stopDemo();demo=[n[0],...demo.slice(1,6),...presets[n[0]]];loadFootOptions()}
 if(cmd==='TEMP'||cmd==='SAVE'){
  stopDemo()
  demo=[...n.slice(0,20),1,1,...n.slice(20,22)]
  delayFields.forEach((key,i)=>footSettings()[key]=n[112+i])
  loadFootOptions()
  playBindings=n.slice(22,26)
  arrangements[n[0]]=n.slice(26,112)
  let id=Number(args[115][0])
  sets[n[0]]=id
  if(id)labels[id-1]=body.split('|')[1]
  presets[n[0]]=demo.slice(6)
 }
 if(cmd==='BEGIN'){blocks=[];target=n[0]}
 if(cmd==='BLOCK')blocks.push(Uint8Array.from(args[1].match(/../g),h=>parseInt(h,16)))
 if(cmd==='END'){
  loadPreviewKit(new Uint8Array(await new Blob(blocks).arrayBuffer()),target)
  let a=document.createElement('a')
  a.href=URL.createObjectURL(new Blob(blocks));a.download=target===9?'FILL.DSB':+$('dest').value?'K0'+$('dest').value+'.DSB':'KIT.DSB';a.click()
  setTimeout(()=>URL.revokeObjectURL(a.href),5000)
 }
 return 'OK'
}
""" + html[html.index('async function run'):]
html=html.replace('<nav>',(base/'panel.html').read_text(encoding='utf8')+'<nav>')
grooves=(base.parent/'Prototype_2_STM32F405/audio_latency/src/grooves.h').read_text(encoding='utf8')
rows=re.findall(r'case Groove::(\w+): return \{"[^"]+", "[^"]+", (\d+), (0x\w+), (0x\w+), (0x\w+)\}',grooves)
grids=[[int(v,0) for v in row[1:]] for row in rows]
assert len(grids)==11
html=html.replace('run(refresh)','const builtins='+json.dumps(grids)+'\n'+(base/'simulation.js').read_text(encoding='utf8')+'\n'+(base/'panel.js').read_text(encoding='utf8')+'\nrun(refresh)')
html=html.replace("if(cmd==='GET')","if(cmd==='GET'||cmd==='TEMP'||cmd==='SAVE')queueMicrotask(drawPanel)\n if(cmd==='GET')")
html=html.replace('</html>', '<script type="application/octet-stream" id="projectKit">'+kit+'</script></html>')
assert 'id="projectKit"' in html
out=base.parent/'build'/'DigiStompBox-preview.html'
out.parent.mkdir(exist_ok=True)
out.write_text(html,encoding='utf8')
