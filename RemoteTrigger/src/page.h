#pragma once
static const char page[] PROGMEM=R"DSB(<!doctype html>
<html lang="fi"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>DigiStompBox • Asetukset</title>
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
#choose0[aria-selected=true],#choose1[aria-selected=true]{background:#98ebc6;color:#10271f}
</style>
<header><h1>DigiStompBox</h1><button id="live">Sulje Wi-Fi</button></header>
<nav><button>Presets</button><button>Kytkimet</button><button>Samplet</button><button>Komppi</button><button>Fillit</button></nav>
<div id="msg" role="status">Yhdistetään…</div>
<main hidden>
<article>
<section><h2>Soitto</h2><div class="row"><select id="slot" aria-label="Preset"></select><button id="load">Lataa</button></div>
<p>Tallenna nykyiset asetukset valittuun paikkaan tai lataa sen aiempi sisältö.</p>
<label>Rumpusetti<select id="bank"></select></label>
<label id="alias">Setin nimi kaikissa preseteissä<input id="name" maxlength="16" placeholder="Rock"></label>
<p id="source"></p>
<div class="grid" id="sound"></div>
<div class="grid">
<label>Jatka · pysäytysviive (s)<input id="stopDelay" type="number" min="1" max="10" value="4"></label>
<label>Alkulaskun iskut<input id="countBeats" type="number" min="1" max="16" value="4"></label>
<label>Crash pysäytyksessä<select id="stopCrash"><option value="0">Pois</option><option value="1">Päällä</option></select></label>
</div>
<small>Jatka-tilassa polkaisu pysäyttää kompin vasta viiveen jälkeen. Viive on vähintään 2,5 polkaisuväliä.</small></section>
<section><h2>Presetin vaihto</h2><div id="fillFields"></div><p>Muokkaa fillien ajoitusta ja ääniä Fillit-välilehdellä.</p></section>
<section><h2>Mikseri</h2><div class="grid" id="mix"></div></section>
</article>
<article hidden><section><h2>Jalkakytkimet</h2>
<p>Valinnat koskevat kaikkia presettejä. Soitto on aktiivinen loopin, fillin tai samplen aikana. Tauko ohittaa soittotilan. Lukittuvalla kytkimellä kumpikin tilanvaihto käynnistää toiminnon.</p>
<div id="foot" class="grid"></div></section></article>
<article hidden>
<section><h2>Koekuuntele pedaalista</h2><div class="grid" id="test"></div></section>
<section><h2>Oma filliääni</h2><p>Yhteinen WAV, enintään 1 s. Toistuu kerran fillin alussa. Valitse tyypiksi Oma WAV presetin asetuksista.</p>
<input id="fillFile" type="file" accept=".wav"><div class="row"><button id="uploadFill">Siirrä WAV</button><button id="testFill">Kuuntele ääni</button></div></section>
<section><h2>SD-kortin rumpusetit</h2>
<label>Tallennuspaikka<select id="dest"></select></label>
<p>Valitse valmis KIT.DSB tai viisi perusääntä ja haluamasi tomit. Käytä PCM16 WAV-tiedostoja (44,1 tai 48 kHz). Selain muuntaa äänet monoksi. Siirron jälkeen valitse Presets, nimeä setti ja tallenna se haluamallesi presetille.</p>
<p>Tyhjät tomipaikat käyttävät synteesiä.</p><label>KIT.DSB<input type="file" id="kit" accept=".dsb"></label>
<details><summary>Rakenna WAV-tiedostoista</summary><div id="files"></div></details>
<p>Yli 320 KiB vaatii QSPI-muistin ja CACHE.OK-luvan kortilla. Pidä virta kytkettynä siirron ajan.</p>
<progress id="progress" value="0" max="1"></progress><button id="upload" class="primary">Siirrä SD-kortille</button></section>
</article>
<article hidden><section><h2>Oma komppi</h2>
<div class="grid"><label>Ruudukko<select id="steps"><option value="16">4/4 · 16</option><option value="12">4/4 · 12 trioli</option><option value="8">4/4 · 8</option><option value="6">3/4 · 6</option></select></label>
<label>Tempo (BPM)<input id="tempo" type="number" min="20" max="300"></label></div>
<p>Napauta ruutuja. Vieritä sivusuunnassa nähdäksesi koko tahdin. Muokkaus valitsee oman kompin ja loopin.</p>
<div id="sequence" class="seq"></div>
<div class="row"><button id="listen" class="primary">Kuuntele</button><button id="clear">Tyhjennä</button></div>
<p>Kuuntelu käyttää kokeiluasetuksia. Käynnistä kuuntelu uudelleen muokkauksen jälkeen.</p>
<button id="use">Valitse oma komppi</button></section></article>
<article hidden><section><h2>Presetin fillit</h2>
<div class="row"><button id="choose0">Filli A</button><button id="choose1">Filli B</button></div>
<div class="grid" id="options0"></div><div class="grid" id="options1" hidden></div>
<p id="fillHint"></p><button id="generateFill">Tuo valittu filli ruudukkoon</button><div id="rollGrid" class="seq"></div>
<div class="row"><button class="primary" id="hearFill">Kuuntele</button><button id="copyFill"></button><button id="clearFill">Tyhjennä</button></div>
<p>Kuuntelu aloittaa fillin heti. Soitossa ajoitus seuraa komppia. Vieritä pitkää kuviota sivusuunnassa.</p>
<button id="assign">Soitossa FS1 → A ja FS2 → B</button>
<p>Kytkinvalinta koskee kaikkia presettejä. Tauon toiminnot säilyvät.</p>
</section></article>
<button id="temp">Kokeile ilman kortille tallennusta</button><button class="primary" id="save">Tallenna preset ja kytkimet</button>
</main>
<script>
const $=id=>document.getElementById(id), msg=s=>$('msg').textContent=s
const voices=['Kick','Snare','Hi-hat','Ride','Crash']
const actions=['Ei käytössä','Edellinen preset','Seuraava preset','Soita / tauko','Pysäytä','Filli A','Hi-hat ↔ ride','Volume −5','Volume +5','Tap tempo','Mykistä ja pysäytä',...voices,...Array.from({length:8},(_,i)=>'Preset '+(i+1)),'Filli B']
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
 group.id='switch'+i;title.textContent='FS'+(i+1)+(i>1?' • optio':'')
 group.append(title);$('foot').append(group)
 add(group.id,'a'+i,'Tauko / pysäytetty',actions)
 add(group.id,'play'+i,'Soiton aikana',[...actions,'Sama kuin tauolla'])
 add(group.id,'l'+i,'Kytkintyyppi',['Palautuva','Lukittuva'])
}
;[['Soittotapa',['Kick','Snare','Vuorottelu','Virveli joka toinen','Yhdessä','Groove']],
['Rytmi',['Rock','Pop','Disco','Half time','Punk','Funk','Reggae','Shuffle','6/8 Ballad','3/4 Waltz','Tom drive','Oma komppi']],
['Kello',['Askel','Seuraa','Jatka','Loop']],['Tempo (BPM)',{type:'number',min:20,max:300}],
['Symbaali',['Hi-hat','Ride']],['Crash-väli (0 pois)',{type:'number',min:0,max:64}],
['Lähtö',['Mono','Stereo']],['Iskuväli',['1/8','1/4','1/2','1/1']],['Alkulasku',['Pois','Päällä']]]
.forEach(([n,v],i)=>add('sound','v'+(i<7?i+6:i+13),n,v))
;[...voices,'Alkulasku','Master'].forEach((n,i)=>{
 let el=add('mix','v'+(13+i),n,{type:'range',min:0,max:100})
 el.oninput=()=>el.parentNode.firstChild.data=n+' · '+el.value+' %'
})
const tracks=[...voices,'Tom high','Tom mid','Tom low']
const fillFields=[
 ['Aloitus',['Heti','Seuraava isku','Seuraava puolitahti','Tahdin loppuun','Seuraava tahti']],
 ['Pituus',['¼ tahtia','½ tahtia','1 tahti','2 tahtia']],
 ['Ääni',['Virveli','Tomit','Virveli ja tomit','Oma WAV','Oma kuvio']],
 ['Crash lopussa',['Ei','Kyllä']],
 ['Taustakomppi',['Korvaa','Soita alla']],
 ['Pitkä painallus',['Yksi filli','Toista pidettäessä']],
 ['Presetin vaihto',['Heti','Seuraava isku','Seuraava puolitahti','—','Seuraava tahti']]
]
fillFields.forEach(([n,v],i)=>{
 add(i===6?'fillFields':'options0','f'+i,n,v)
 if(i<6)add('options1','b'+i,n,v)
})
$('f6').options[3].remove()
let masks=Array(8).fill(0),startTime=null
const size=()=>+$('steps').value
function useGrid(){
 $('v6').value=5;$('v7').value=11;$('v8').value=3
 $('v9').value=$('tempo').value
}
function drawGrid(isFill=false){
 let g=$(isFill?'rollGrid':'sequence'),n=isFill?fillSteps(fillSlot):size()
 g.replaceChildren()
 g.style.gridTemplateColumns='76px repeat('+n+',minmax(30px,1fr))'
 for(let r=-1;r<8;r++){
  let label=document.createElement('span')
  label.textContent=r<0?'Askel':tracks[r];g.append(label)
  for(let i=0;i<n;i++){
   let c=document.createElement(r<0?'span':'button')
   c.dataset.step=i
   if(i%(isFill?4:n===6?2:n/4)===0)c.classList.add('beat')
   if(r<0)c.textContent=i+1
   else{
    c.setAttribute('aria-label',(isFill?'Filli '+(fillSlot?'B ':'A '):'')+tracks[r]+' '+(i+1))
    c.setAttribute('aria-pressed',isFill?!!(fillNotes[fillSlot][i]&(1<<r)):!!(masks[r]&(1<<i)))
    c.onclick=()=>{
     if(isFill){
      fillNotes[fillSlot][i]^=1<<r
      option(fillSlot,2).value=4;$('generateFill').hidden=true
      c.setAttribute('aria-pressed',!!(fillNotes[fillSlot][i]&(1<<r)))
      $('fillHint').textContent='Oma kuvio · '+n+' askelta · 1/16 · '+$('v9').value+' BPM'
      return
     }
     masks[r]^=1<<i;c.setAttribute('aria-pressed',!!(masks[r]&(1<<i)))
     useGrid();msg('Oma komppi · kokeile tai tallenna muutokset')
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
 $('listen').textContent='Kuuntele'
}
function beginListen(){
 endListen()
 startTime=performance.now()
 let n=size(),dt=60000/+$('tempo').value*(n===6?3:4)/n
 $('listen').textContent='Pysäytä'
 auditionTimer=setInterval(()=>cursor(Math.floor((performance.now()-startTime)/dt)%n),30)
}
$('listen').onclick=()=>{
 if(startTime!==null)return run(async()=>{await api('QUIET');endListen();msg('Pysäytetty')})
 useGrid();return apply(false,true)
}
$('steps').onchange=()=>{drawGrid();useGrid()}
$('tempo').oninput=()=>{$('v9').value=$('tempo').value}
$('v9').oninput=()=>{$('tempo').value=$('v9').value}
$('clear').onclick=()=>{if(confirm('Tyhjennä komppi?')){masks.fill(0);drawGrid();useGrid()}}
$('use').onclick=()=>{useGrid();msg('Oma komppi valittu · tallenna presettiin')}
$('uploadFill').onclick=()=>run(async()=>{
 let wav=$('fillFile').files[0]
 if(!wav||wav.size>5000000)throw Error('Valitse fillin WAV')
 let a=decode(await wav.arrayBuffer())
 if(!a.length||a.length>48000)throw Error('Oma filliääni voi olla enintään 1 sekunti')
 let empty=new Int16Array(1)
 if(confirm('Korvataanko yhteinen filliääni?'))await transfer(pack([a,empty,empty,empty,empty]),9)
})
$('testFill').onclick=()=>run(async()=>{await api('TEST 8');msg('Oma filliääni')})

tracks.forEach((n,i)=>{
 let b=document.createElement('button');b.textContent=n
 b.onclick=()=>run(async()=>{await api('TEST '+i);msg(n)})
 $('test').append(b);add('files','w'+i,n,{type:'file',accept:'.wav'})
})
let names=Array(8).fill('')
function kitLabel(id){
 return id? id+'. '+(names[id-1]||'K0'+id+'.DSB'):'Oletus · KIT.DSB / ROM'
}
function selectBank(id){
 $('bank').value=id
 $('alias').hidden=!id
 $('name').value=id?names[id-1]:''
 $('source').textContent=id?'K0'+id+'.DSB · enintään 16 ASCII-merkkiä nimessä':'Käytä oletussettiä'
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
 $('copyFill').textContent=which?'Kopioi A → B':'Kopioi B → A'
 $('hearFill').textContent='Kuuntele '+(which?'B':'A')
 const count=fillSteps(which)
 const field=option(which,2)
 $('generateFill').hidden=+field.value>2
 $('fillHint').textContent=(field.value==='4'?'Oma kuvio':'Ruudun napautus vaihtaa oman kuvion käyttöön')+' · '+count+' askelta · 1/16 · '+$('v9').value+' BPM'
 drawGrid(true)
}
$('generateFill').onclick=()=>{
 const notes=fillNotes[fillSlot],type=+option(fillSlot,2).value
 if(type>2||notes.some(Boolean)&&!confirm('Korvataanko oma kuvio?'))return
 notes.fill(0)
 for(let j=0;j<fillSteps(fillSlot);j++)notes[j]=1<<(type===0||type===2&&!(j%2)?1:5+j%3)
 option(fillSlot,2).value=4;showFill(fillSlot)
}
for(let k=0;k<2;k++){
 $('choose'+k).onclick=()=>showFill(k)
 for(let i=1;i<=2;i++)option(k,i).onchange=()=>showFill(k)
}
$('clearFill').onclick=()=>{
 if(!confirm('Tyhjennä tämän fillin kaikki askeleet?'))return
 fillNotes[fillSlot].fill(0);option(fillSlot,2).value=4;showFill(fillSlot)
}
$('copyFill').onclick=()=>{
 if(!confirm('Korvaa valitun fillin kuvio ja asetukset toisen fillin kopiolla?'))return
 fillNotes[fillSlot]=fillNotes[1-fillSlot].slice()
 for(let i=0;i<6;i++)option(fillSlot,i).value=option(1-fillSlot,i).value
 showFill(fillSlot)
}
$('assign').onclick=()=>{
 $('play0').value=5;$('play1').value=24
 msg('Soiton aikana FS1 → A ja FS2 → B. Tallenna tai kokeile.')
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
async function api(body){
 let r=await fetch('/api',{method:'POST',headers:{'X-Digi':'1','Content-Type':'text/plain'},body})
 let v=await r.text()
 if(!r.ok)throw Error(v==='TIMEOUT'?'UART ei vastaa':'Toiminto epäonnistui. Tarkista SD, tiedostot ja kytkentä.')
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
async function refresh(){
 let v=(await api('GET')).split(' ').map(Number)
 if(v.length!==117)throw Error('Tarkista laiteohjelman versio')
 let [id,...titles]=(await api('KITS')).split('|')
 if(titles.length!==8)throw Error('Tarkista KITS-versio')
 names=titles;kitOptions(+id)
 endListen()
 $('slot').value=v[0]
 for(let j=0;j<7;j++)$('f'+j).value=v[28+j]
 for(let j=0;j<6;j++)$('b'+j).value=v[44+j]
 delayFields.forEach((key,i)=>$(key).value=v[114+i])
 fillNotes=[v.slice(50,82),v.slice(82,114)]
 $('steps').value=v[35];$('tempo').value=v[9];masks=v.slice(36,44);drawGrid()
 for(let i=0;i<4;i++){$('a'+i).value=v[i+2];$('play'+i).value=v[i+24];$('l'+i).value=(v[1]>>i)&1}
 for(let i=6;i<22;i++){let el=$('v'+i);el.value=v[i<20?i:i+2];if(el.oninput)el.oninput()}
 showFill(fillSlot)
 document.querySelector('main').hidden=false
 msg('SETUP   ·   SD '+(v[20]?'OK':'puuttuu')+'   ·   SPI '+(v[21]?'OK':'ei käytössä'))
}
$('load').onclick=()=>run(async()=>{await api('LOAD '+$('slot').value);await refresh()})
function apply(persist,listen=false){return run(async()=>{
 let v=[+$('slot').value,0]
 for(let i=0;i<4;i++){v[1]|=+$('l'+i).value<<i;v.push(+$('a'+i).value)}
 for(let i=6;i<22;i++){let e=$('v'+i);if(!e.value||!e.checkValidity())throw Error('Tarkista arvot');v.push(+e.value)}
 for(let i=0;i<4;i++)v.push(+$('play'+i).value)
 for(let j=0;j<7;j++)v.push(+$('f'+j).value)
 v.push(size(),...masks)
 for(let j=0;j<6;j++)v.push(+$('b'+j).value)
 v.push(...fillNotes[0],...fillNotes[1])
 for(let key of delayFields){
  let e=$(key)
  if(!e.value||!e.checkValidity())throw Error('Tarkista poljennan asetukset')
  v.push(+e.value)
 }
 if(persist&&!confirm('Korvataanko preset '+(v[0]+1)+' ja tallennetaanko kytkimet?'))return
 let id=+$('bank').value,title=$('name').value.trim()
 if(/[^ -~]|[|]/.test(title))throw Error('Käytä nimeen ASCII-merkkejä ilman pystyviivaa')
 msg('Ladataan settiä… Älä katkaise virtaa.')
 await api((persist?'SAVE ':'TEMP ')+v.join(' ')+' '+id+'|'+title)
 endListen()
 if(listen===true){await api('LISTEN');beginListen()}
 else if(listen){await api(listen);beginFillPreview(listen==='FILLB'?1:0)}
 if(id)names[id-1]=title
 kitOptions(id);msg(persist?'Tallennettu SD-kortille':'Käytössä · preset ja kytkimet vain RAM-muistissa')
})}
$('temp').onclick=()=>apply(false)
$('save').onclick=()=>apply(true)
$('live').onclick=()=>run(async()=>{await api('LIVE');document.querySelector('main').hidden=true;msg('LIVE · Wi-Fi suljettu')})
function decode(buffer){
 let d=new DataView(buffer),fmt=0,start=0,size=0
 if(d.getUint32(0)!==0x52494646||d.getUint32(8)!==0x57415645)throw Error('Virheellinen WAV')
 for(let i=12;i+8<=buffer.byteLength;){
  let n=d.getUint32(i+4,true),tag=d.getUint32(i)
  if(i+8+n>buffer.byteLength)throw Error('Katkennut WAV')
  if(tag===0x666d7420&&n>=16)fmt=i+8
  if(tag===0x64617461){start=i+8;size=n}
  i+=8+n+(n&1)
 }
 let c=d.getUint16(fmt+2,true),rate=d.getUint32(fmt+4,true)
 if(!fmt||!size||d.getUint16(fmt,true)!==1||d.getUint16(fmt+14,true)!==16||![1,2].includes(c)||![44100,48000].includes(rate)||size%(c*2))throw Error('Tarvitaan PCM16 WAV, mono tai stereo, 44,1/48 kHz')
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
 if(f&&f.size>max)throw Error('Paketti on liian suuri')
 const toms=[5,6,7].some(i=>$('w'+i).files.length)
 for(let i=0;i<(toms?8:5);i++){
  let wav=$('w'+i).files[0]
  if(f&&wav)throw Error('Valitse vain yksi lähde')
  if(i>=5&&!wav){parts.push(new Int16Array(0));continue}
  if(!f){if(!wav||wav.size>5000000)throw Error('Tarkista '+tracks[i]);parts.push(decode(await wav.arrayBuffer()))}
 }
 let data=f?new Uint8Array(await f.arrayBuffer()):pack(parts)
 if(data.length>max||data.length<42)throw Error('Tarkista paketin koko')
 let id=+$('dest').value
 if(!confirm('Korvataanko '+kitLabel(id)+' ('+Math.ceil(data.length/1024)+' KiB)? Muutos koskee kaikkia settiä käyttäviä presettejä.'))return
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
   msg('Siirretään '+Math.round($('progress').value*100)+' %')
  }
  await api('END');if(id===9){msg('Filliääni ladattu');return}selectBank(id);msg('Setti tarkistettu. Tallenna valinta Presets-sivulla.')
 }catch(e){await api('ABORT').catch(()=>{});throw e}
}
run(refresh)
</script></html>)DSB";
