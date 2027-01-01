"""Generate a standalone, offline editor demo from the actual ESP32 page."""
from pathlib import Path
import re, json, base64, sys
base = Path(__file__).resolve().parent
sys.path.insert(0, str(base.parent/'Prototype_2_STM32F405/audio_latency/scripts'))
from make_kit import encode
kit = base64.b64encode(encode(base.parent/'audiofiles')).decode('ascii')
html = (base/'src/page.h').read_text(encoding='utf8').split('R"DSB(')[1].split(')DSB"')[0]
html = html.replace('<nav>', '<p>PREVIEW · No pedal connected. Reloading resets pedal settings. Saved grooves and fills stay in this browser. Transfers download a kit to your device.</p><nav>')
html = html.replace('then save the pedal preset to keep it on the pedal.', 'then save the preset for this session.')
html = html.replace('Preview on pedal', 'Preview in simulator')
html = html.replace('Close Wi-Fi','Restart').replace('Transfer to SD card','Download KIT.DSB')
html = html.replace('LIVE   ·   SD ', 'DEMO   ·   SD ').replace('Kit verified. Save your selection on the Presets tab.', 'KIT.DSB created locally.')
html = html.replace("msg('Saved to SD card')","msg('Saved in preview')").replace("persist?'Saved to SD card'", "persist?'Saved in preview'")
html = html.replace('Preview starts immediately. During playback, fills follow the groove timing.', 'Listen plays the fill immediately. Use Fill A or B in the live controls to follow the selected timing.')
html = html.replace('Custom groove · preview or save changes', 'Custom groove · changes applied')
html = html.replace('endListen()\n if(listen===true)', 'if(!playing)endListen()\n if(listen===true)')
html = html[:html.index('let requestQueue=')] + """
let demo=[0,0,1,2,0,0,5,0,2,120,0,0,0,100,100,100,100,100,100,85,1,1,1,1]
let presets=Array.from({length:8},()=>demo.slice(6))
let arrangements=Array.from({length:8},()=>[4,2,4,0,0,0,4,16,0,0,0,0,0,0,0,0,4,2,4,0,0,0,...seedFill(0,16),...seedFill(1,16)])
let currentGrid=arrangements[0].slice(),currentKit=1,target=0
let sets=[1,5,0,0,0,0,0,0],labels=['Rock','','','',"80's Pop",'','','']
let doubleBindings=[0,0,0,0],playBindings=[5,24,25,25],blocks=[]
async function api(body){
 let [cmd,...args]=body.split(' '),n=args.map(Number)
 if(cmd==='KITS')return [sets[demo[0]],...labels].join('|')
 if(cmd==='GET')return [...demo,...playBindings,...currentGrid,...delayFields.map(key=>footSettings()[key]),...doubleBindings].join(' ')
 if(cmd==='FILLA'||cmd==='FILLB'){queueFill(4,false,cmd==='FILLB'?1:0,true)}
 if(cmd==='TEST')hitSound(n[0])
 if(cmd==='LISTEN')previewBeat=-1
 if(cmd==='LIVE')location.reload()
 if(cmd==='LOAD'){
  stopDemo();demo=[n[0],...demo.slice(1,6),...presets[n[0]]]
  currentGrid=arrangements[n[0]].slice();currentKit=sets[n[0]];loadFootOptions()
 }
 if(cmd==='TEMP'||cmd==='SAVE'){
  syncEditor(n,Number(args[119][0]))
  if(cmd==='SAVE'){
   const id=n[0]
   footOptions[id]={...footSettings()}
   demo[0]=id
   arrangements[id]=currentGrid.slice()
   sets[id]=currentKit
   if(currentKit)labels[currentKit-1]=body.split('|')[1]
   presets[id]=demo.slice(6)
  }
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
html=html[:html.index('// Hardware editor only.')]+html[html.rindex('run(refresh)'):]
html=html.replace('<nav>',(base/'panel.html').read_text(encoding='utf8')+'<nav>')
grooves=(base.parent/'Prototype_2_STM32F405/audio_latency/src/grooves.h').read_text(encoding='utf8')
rows=re.findall(r'case Groove::(\w+): return \{"[^"]+", "[^"]+", (\d+), (0x\w+), (0x\w+), (0x\w+)\}',grooves)
grids=[[int(v,0) for v in row[1:]] for row in rows]
assert len(grids)==11
assert 'const builtins='+json.dumps(grids) in html, 'Update the editor grids to match grooves.h'
html=html.replace('run(refresh)',(base/'simulation.js').read_text(encoding='utf8')+'\n'+(base/'panel.js').read_text(encoding='utf8')+'\n'+(base/'live.js').read_text(encoding='utf8')+'\nrun(refresh)')
html=html.replace("if(cmd==='GET')","if(cmd==='GET'||cmd==='TEMP'||cmd==='SAVE')queueMicrotask(drawPanel)\n if(cmd==='GET')")
html=html.replace('</html>', '<script type="application/octet-stream" id="projectKit">'+kit+'</script></html>')
assert 'id="projectKit"' in html
out=base.parent/'build'/'DigiStompBox-preview.html'
out.parent.mkdir(exist_ok=True)
out.write_text(html,encoding='utf8')
