from pathlib import Path
import math,uuid,json,heapq,csv,re
P=Path(__file__).resolve().parent
name='DigiStompBox_Mainboard_V1_1'
def uid(s):return str(uuid.uuid5(uuid.NAMESPACE_URL,name+'/'+s))
def xy(x,y):return f'{x:.5f} {y:.5f}'
def pos(x,y):return xy(150+x,100+y)
def effects(size=1.27,just=''):return f'(effects(font(size {size} {size})) {just})'
G,V,W='GND','3V3','5V'
pins={}
for line in (P/'refs/map.txt').read_text(encoding='utf-8-sig').splitlines():
 i,p,x,y,w,d=line.split()
 pins[int(i)]=(p.split('(')[0],float(x),-float(y))
assert list(pins)==list(range(1,93)) and pins[1]==(V,-19.05,-26.67)
# Independent row pairs from WeAct V1.2 schematic page 1.
p2='GND 3V3 PE2 PE3 PE4 PE5 PE6 Vbat PC13 NRST PC0 PC1 PC2 PC3 GND VREF+ PA0 PA1 PA2 PA3 PA4 PA5 PA6 PA7 PC4 PC5 PB0 PB1 PB2 PE7 PE8 PE9 PE10 PE11 PE12 PE13 PE14 PE15 PB10 PB11 3V3 5V GND GND'.split()
p1='GND 5V PE1 PE0 PB9 PB8 PB7 PB6 PB5 PB4 PB3 PD7 PD6 PD5 PD4 PD3 PD2 PD1 PD0 PC12 PC11 PC10 PA15 PA12 PA11 PA10 PA9 PA8 PC9 PC8 PC7 PC6 PD15 PD14 PD13 PD12 PD11 PD10 PD9 PD8 PB15 PB14 PB13 PB12'.split()
for j in range(44):
 assert pins[(j^1)+1][0]==p2[j] and pins[88-j][0]==p1[j]
reserved=set('PE3 PE2 Vbat NRST PC13 VREF+ PB2 PE10 PE11 PE12 PE13 PE14 PD11 PD12 PD13 PC8 PC9 PA11 PA12 PC10 PC11 PC12 PD2 PD4 PD6 PD7 PB3 PB4 PB6 SWDIO SWCLK'.split())
panel=[V,G,'PB8','PB9','PE0','PE1','PB7','PB5','PD5']
dac=[G,'PB13','PB15','PB12',G,W]
piezo=[V,G,'PA1']
active=set(panel+dac+piezo)
free=[n for n,(p,x,y) in pins.items() if p not in active|reserved]
# PD4 and PD6 are linked to card detect / flash CS on some revisions.
nets={i:(None if p in reserved or i in [87,89,92] else p) for i,(p,x,y) in pins.items()}
print(len(free),[pins[i][0] for i in free])
S={};F={};sch=[];pcb=[];obs=[];points={};silk=[];wire=[];matrix=[]
root='fcc7d35f-c22f-4fb3-a2fd-a28544b99336'
lib=P/'lib'/'Stomp.pretty';lib.mkdir(exist_ok=True)
def label(n,x,y,d):
 if not n:return f'(no_connect(at {xy(x,y)})(uuid "{uid(str((x,y)))}"))'
 return f'(label "{n}"(at {xy(x,y)} {180 if d<0 else 0}){effects(1.05,"(justify "+("right" if d<0 else "left")+" bottom)")}(uuid "{uid(str((x,y,n)))}"))'
def text(s,x,y,size=1.4):
 sch.append(f'(text "{s}"(exclude_from_sim no)(at {xy(x,y)} 0){effects(size,"(justify left bottom)")}(uuid "{uid(s+xy(x,y))}"))')
def symbol(key,ref,values,wide):
 a=[];loc=[]
 count=len(values)
 sides=2 if count>25 else 1
 h=math.ceil(count/sides)*1.27
 for j,p in enumerate(values):
  d=-1 if j<count/sides else 1
  off=(j%(count//sides))*2.54-h+1.27
  x=d*(wide+5.08)
  a.append(f'(pin passive line(at {xy(x,-off)} {0 if d<0 else 180})(length 5.08)(name "{p}"{effects(1.0)})(number "{j+1}"{effects(.9)}))')
  loc.append((x,off,d))
 shape=f'(rectangle(start {-wide} {h})(end {wide} {-h})(stroke(width 0.254)(type default))(fill(type background)))'
 if key in ['R0805','C0805']:
  cap=key.startswith('C');w=.508 if cap else 2.54
  shape=''.join(f'(polyline(pts(xy {d*w} -1.52)(xy {d*w} 1.52))(stroke(width .36)(type default))(fill(type none)))' for d in (-1,1)) if cap else '(rectangle(start -2.54 1.016)(end 2.54 -1.016)(stroke(width .25)(type default))(fill(type none)))'
  a=[f'(pin passive line(at {d*6.35} 0 {0 if d<0 else 180})(length {6.35-w})(name "~"{effects(1)})(number "{i}"{effects(.7)}))' for i,d in enumerate([-1,1],1)]
  loc=[(-6.35,0,-1),(6.35,0,1)]
 S[key]=(f'''(pin_names(offset 0.8))(exclude_from_sim no)(in_bom yes)(on_board yes)
 (property "Reference" "{ref}"(at 0 {h+4} 0){effects()})
 (property "Value" "{key}"(at 0 {h+1.8} 0){effects()})
 (property "Footprint" "Stomp:{key}"(at 0 0 0)(hide yes){effects()})
 (symbol "{key}_0_1"{shape})
 (symbol "{key}_1_1"{''.join(a)})''',loc,h)
def rect(x,y,u,v,lay,w=.12):
 return f'(fp_rect(start {xy(x,y)})(end {xy(u,v)})(stroke(width {w})(type default))(fill none)(layer "{lay}"))'
def makefp(key,pads,body,extra='',smd=False):
 out=rect(*body,'F.Fab')+rect(body[0]-.22,body[1]-.22,body[2]+.22,body[3]+.22,'F.CrtYd',.05)+extra
 def pad(j,x,y,n):
  if smd:return f'(pad "{j}" smd roundrect(at {xy(x,y)})(size 1.025 1.4)(layers "F.Cu" "F.Paste" "F.Mask")(roundrect_rratio 0.2){n})'
  return f'(pad "{j}" thru_hole {"rect" if j==1 else "circle"}(at {xy(x,y)})(size 1.7 1.7)(drill {0.9 if key==m else 1.0})(layers "*.Cu" "*.Mask"){n})'
 F[key]=(out,pad,pads,smd)
 st=''.join(pad(j+1,*p,'') for j,p in enumerate(pads))
 (lib/(key+'.kicad_mod')).write_text(f'(footprint "{key}"(version 20240108)(generator pcbnew)(layer "F.Cu")(attr {"smd" if smd else "through_hole"}){out}{st})')
def add(key,r,ns,sx,sy,bx,by,dnp=False,back=False,value=None,code=None):
 s,loc,h=S[key];u=uid(r);v=value or key
 assert len(ns)==len(loc)
 def prop(k,t,x,y,hidden=''):
  return f'(property "{k}" "{t}"(at {xy(x,y)} 0){hidden}{effects(1.12)})'
 hide='(hide yes)'
 fields=prop('Reference',r,sx,sy-h-4)+prop('Value',v,sx,sy-h-1.9)+prop('Footprint','Stomp:'+key,sx,sy,hide)
 if code:fields+=prop('LCSC',code,sx,sy,hide)
 dn='yes' if dnp else 'no'
 a=f'(symbol(lib_id "Stomp:{key}")(at {xy(sx,sy)} 0)(unit 1)(in_bom yes)(on_board yes)(dnp {dn})(uuid "{u}")'+fields
 for j,(x,y,d) in enumerate(loc):
  a+=f'(pin "{j+1}"(uuid "{uid(r+":"+str(j))}"))'
  sch.append(label(ns[j],sx+x,sy+y,d))
 sch.append(a+f'(instances(project "{name}"(path "/{root}"(reference "{r}")(unit 1)))))')
 body,pad,pads,smd=F[key];side='B' if back else 'F'
 a=f'(footprint "Stomp:{key}"(layer "{side}.Cu")(uuid "{uid("pcb"+r)}")(at {pos(bx,by)})'
 for k,t in [('Reference',r),('Value',v)]:
  a+=f'(property "{k}" "{t}"(at 0 0)(layer "{side}.Fab")(hide yes){effects(.75)})'
 a+=f'(path "/{u}")(sheetname "")(sheetfile "{name}.kicad_sch")(attr {"smd" if smd else "through_hole"} {"dnp" if dnp else ""})'+body
 for j,((x,y),n) in enumerate(zip(pads,ns)):
  net=f'(net "{n}")' if n else f'(net "unconnected-({r}-{pins[j+1][0]}-Pad{j+1})")'
  a+=pad(j+1,x,y,net+'(pintype "passive")')
  obstacle(bx+x,by+y,.88 if smd else 1.22 if j==0 else .86,n,side if smd else '*')
  points[r,j+1]=(bx+x,by+y)
 if back:a=a.replace('"F.','"B.')
 pcb.append(a+')')
def obstacle(x,y,r,n='',side='*'):obs.append((x,y,r,n,side))
def line(n,side,ps,w=.2):
 for (x,y),(a,b) in zip(ps,ps[1:]):
  if math.dist((x,y),(a,b))<.001:continue
  pcb.append(f'(segment(start {pos(x,y)})(end {pos(a,b)})(width {w})(layer "{side}.Cu")(net "{n}"))')
  k=math.ceil(math.hypot(a-x,b-y)/.28)
  for i in range(k+1):obstacle(x+(a-x)*i/k,y+(b-y)*i/k,w/2,n,side)
def via(x,y,n):
 pcb.append(f'(via(at {pos(x,y)})(size 0.65)(drill 0.30)(layers "F.Cu" "B.Cu")(net "{n}"))')
 obstacle(x,y,.33,n)
def mark(txt,x,y,size=.85,side='F',ang=0):
 pcb.append(f'(gr_text "{txt}"(at {pos(x,y)} {ang})(layer "{side}.SilkS")(effects(font(size {size} {size})(thickness {max(.13,size*.15):.3f})){"(justify mirror)" if side=="B" else ""}))')
m='WeAct_H743VIT6_096'
symbol(m,'U',[p for p,x,y in pins.values()],10.16)
extra=rect(-20.32,-33.44,20.32,32.45,'F.SilkS',.15)+'''(fp_circle(center -19.05 -28.35)(end -18.73 -28.35)(stroke(width 0.16)(type default))(fill solid)(layer "F.SilkS"))
(model "${KIPRJMOD}/lib/WeAct.step"(offset(xyz -20.32 -33.44 11))(scale(xyz 1 1 1))(rotate(xyz 0 0 0)))'''
for xx in [-16.51,19.05]:
 extra+='(model "${KICAD11_3DMODEL_DIR}/Connector_PinSocket_2.54mm.3dshapes/PinSocket_2x22_P2.54mm_Vertical.step"(offset(xyz '+str(xx)+' 26.67 0))(scale(xyz 1 1 1))(rotate(xyz 0 0 0)))'
for x in [-17.78,17.78]:
 for y in [-30.69,30.69]:
  extra+=f'(pad "" np_thru_hole circle(at {xy(x,y)})(size 3.1 3.1)(drill 3.1)(layers "*.Cu" "*.Mask"))'
  obstacle(x,y,2.7)
makefp(m,[(x,y) for p,x,y in pins.values()],(-20.32,-33.44,20.32,33.44),extra)
add(m,'U1',list(nets.values()),58.42,100.33,0,0,value='WeAct STM32H743VIT6 0.96')

def connector(r,ns,x,y,sx,sy,duo=False):
 key='Header_'+('2x22' if duo else '1x%02d'%len(ns))
 if key not in S:
  symbol(key,'J',[str(j+1) for j in range(len(ns))],5.08)
  pads=[((i%2)*2.54,(i//2)*2.54) if duo else (i*2.54,0) for i in range(len(ns))]
  b=(-1.27,-1.27,pads[-1][0]+1.27,pads[-1][1]+1.27)
  model='(model "${KICAD11_3DMODEL_DIR}/Connector_PinHeader_2.54mm.3dshapes/PinHeader_'+key[7:]+'_P2.54mm_Vertical.step"(offset(xyz 0 0 0))(scale(xyz 1 1 1))(rotate(xyz 0 0 -90)))' if not duo else ''
  makefp(key,pads,b,rect(*b,'F.SilkS')+model)
 add(key,r,ns,sx,sy,x,y,duo or r in ("J8","J9"))
for sign,ref,sx in [(-1,'J1',116.84),(1,'J2',162.56)]:
 nn=[]
 for row in range(22):
  y=-26.67+2.54*row
  for x in ([41.91,39.37] if sign<0 else [39.37,41.91]):
   px=16.51 if x==41.91 else 19.05
   i=next(i for i,(p,X,Y) in pins.items() if abs(X-sign*px)<.01 and abs(Y-y)<.01)
   nn.append(pins[i][0] if i in free else V if row==0 and x==39.37 else G)
 connector(ref,nn,-41.91 if sign<0 else 39.37,-26.67,sx,80.01,True)
 mark(ref+'  AUX',sign*40.64,-30)
connector('J3',panel,3.81,-38.1,38.1,201.93)
connector('J4',dac,22.86,30.48,91.44,201.93)
connector('J5',piezo,-29.21,-8.89,144.78,201.93)
for key,t in [('R0805','R'),('C0805','C')]:
 symbol(key,t,['1','2'],3.81)
 makefp(key,[(-1,0),(1,0)],(-1.54,-.74,1.54,.74),smd=True)
# front = outer module column, rear = inner. Same rail vias for each pair.
vias=set()
for k,i in enumerate(free):
 p,x,y=pins[i];z=1 if x>0 else -1;back=abs(x)<18;side='B' if back else 'F'
 a=lambda d:(z*d,y)
 start=[(x,y)]
 if back:start+=[(z*17.78,y-1.27),(z*20.32,y-1.27),(z*21.59,y)]
 end=[a(39.37)] if not back else [(z*38.1,y-1.27),(z*40.64,y-1.27),a(41.91)]
 paths=start
 sx=226.06+121.92*(k//15);sy=48.26+22.86*(k%15)
 text(f'{i:02}  {p}   /  {side}',sx-20,sy-7.5,1.35)
 for j,(net,kind,r) in enumerate([(V,'R0805','R'+str(i*2-1)),(G,'R0805','R'+str(i*2)),(G,'C0805','C'+str(i))]):
  d=22.86+5.08*j
  add(kind,r,[p,net] if z>0 else [net,p],sx+36.83*j,sy,z*(d+1),y,True,back,'DNP '+('UP','DN','C')[j])
  paths.append(a(d))
  if (round(y,3),z,j) not in vias:
   via(*a(d+3.16),net);vias.add((round(y,3),z,j))
  line(net,side,[a(d+2),a(d+3.16)],.28)
  paths.extend([(z*(d+1.15),y+1.15),(z*(d+3.93),y+1.15)])
 paths+=[a(37.8)]+end
 line(p,side,paths)
 row=round((y+26.67)/2.54)
 matrix.append([p,i,'J1' if z<0 else 'J2',2*row+1+int(back==(z>0)),side,'R'+str(i*2-1),'R'+str(i*2),'C'+str(i)])
 if z<0 or y<4 or y>23:mark(p,z*45.4,y,.8,side)
text('04    /    FOOTSWITCHES    1 = INPUT    2 = GND',26,310,2)
for k,p in enumerate(['PC7','PC6','PD15','PD14']):
 y=6.35+5.08*k
 r='J'+str(6+k)
 connector(r,[p,G],46.0,y,45.72+40.64*k,327.66)
 mark('FS'+str(k+1)+'  G',47.3,y-2.45,.8)
 x0,y0=points['J2',31+k]
 # Leave inner row through the adjacent gap between outer pads.
 path=[(x0,y0)]
 if not k%2:path.extend([(40.64,y0-1.27),(43.18,y0-1.27)])
 else:path.append((43.18,y0))
 line(p,'F',path+[(44.45,y),(46,y)])
text('J6 Previous    J7 Next    J8 / J9 optional. Shared with J2.31-34.',26,346)
text('J2.37 GND    38 PD10 trigger    39 PD9 RX    40 PD8 TX',26,354)
for x in [-48,48]:
 for y in [-41,29]:
  pcb.append(f'(footprint "MountingHole_3.2mm"(layer "F.Cu")(at {pos(x,y)})(attr exclude_from_pos_files exclude_from_bom board_only)(pad "" np_thru_hole circle(at 0 0)(size 3.2 3.2)(drill 3.2)(layers "*.Cu" "*.Mask")))')
  obstacle(x,y,3.2)
mark('DIGI STOMPBOX',-25,-40,1.8)
mark('MAINBOARD   /   V1.1   +     H743',-25,-36.8,1)
mark('J3   PANEL    3V3  G  CL  DA  A  B  SW  OK  BK',13.97,-41.4,.85)
mark('J4   DAC',32,24.5,.9)
mark('S  B  D  L  G  5',29.21,27.7,.85)
mark('J5 + G D',-34.4,-8.89,.8)
mark('J1 / J2    1 = SQUARE',-32,30.5,.8,'B')
mark('USB-C',6,30,.95,'B')
for z in [-1,1]:
 for side in ['F','B']:
  for j,txt in enumerate(['UP','DN','C']):
   mark(txt,z*(23.86+5.08*j),-29.4,.8,side)
text('01    /    WEACT H743    +    AUXILIARY HEADERS',26,24,2.4)
text('02    /    PANEL                 I2S DAC                  PIEZO',26,174,2.2)
text('03    /    OPTIONAL GPIO NETWORKS      |      0805     /     DO NOT POPULATE',206,24,2.4)
text('U1 pad   /   GPIO   /   side                   UP = 3V3      DN = GND      C = GND',206,32)
for k,s in enumerate(['J3     3V3  GND  SCL  SDA  TRA  TRB  PSH  CON  BAK','J4     SCK=GND  BCK  DIN  LCK  GND  VIN=5V','J5     3V3  GND  DO    /    LM393 module only','USB-C power via U1 only. Do not backfeed the rails.','J1, J2 optional. Ground positions are intentional.','USB, memory and TFT signals stay on U1.','See pin-map.csv and expansion.csv for assembly.']):
 text(s,26,232+k*8,1.55)
def library(prefix):
 return ''.join(f'(symbol "{prefix}{k}"{a})' for k,(a,b,c) in S.items())
(P/'lib/Stomp.kicad_sym').write_text('(kicad_symbol_lib(version 20231120)(generator kicad_symbol_editor)'+library('')+')')
for kind,fn in [('sym','Stomp.kicad_sym'),('fp','Stomp.pretty')]:
 (P/(kind+'-lib-table')).write_text('('+kind+'_lib_table\n (version 7)\n (lib (name "Stomp")(type "KiCad")(uri "${KIPRJMOD}/lib/'+fn+'")(options "")(descr "Mainboard V1")))')
assert len(matrix)==39
(P/(name+'.kicad_sch')).write_text(f'(kicad_sch(version 20250114)(generator eeschema)(uuid "{root}")(paper "A2")(title_block(title "DigiStompBox   /   Mainboard")(rev "V1.1"))(lib_symbols {library("Stomp:")})'+ '\n'.join(sch)+'(sheet_instances(path "/"(page "1"))))',encoding='utf8')
with (P/'expansion.csv').open('w',newline='') as f:
 csv.writer(f).writerows([['GPIO','U1','Header','Pin','Side','UP','DOWN','C']]+matrix)
with (P/'pin-map.csv').open('w',newline='') as f:
 csv.writer(f).writerows([['U1','Name','X_mm','Y_mm','Net','WeAct_V1.2_p1','View']]+[[i,p,x,y,nets[i] or 'NC',f'P2.{((i-1)^1)+1}' if i<=44 else f'P1.{89-i}' if i<=88 else f'P3.{i-88}','top USB down'] for i,(p,x,y) in pins.items()])

def route(n,A,B,w):
 g=.254
 def grid(t):return tuple(round(x/g) for x in t)
 a,b=grid(A),grid(B);solutions=[]
 for side in ['F','B']:
  bad=set()
  for x,y,r,net,l in obs:
   if net==n or l not in (side,'*'):continue
   R=r+.214+w/2
   if x<min(A[0],B[0])-13-R or x>max(A[0],B[0])+13+R or y<min(A[1],B[1])-13-R or y>max(A[1],B[1])+13+R:continue
   for u in range(math.floor((x-R)/g),math.ceil((x+R)/g)+1):
    for v in range(math.floor((y-R)/g),math.ceil((y+R)/g)+1):
     if (u*g-x)**2+(v*g-y)**2<R**2:bad.add((u,v))
  Q=[(0,0,a,(0,0))];cost={a:0};prev={}
  while Q:
   _,val,pt,old=heapq.heappop(Q)
   if pt==b:
    path=[pt]
    while pt!=a:
     pt=prev[pt];path.append(pt)
    ps=[A];last=None
    for p,q in zip(path[::-1],path[-2::-1]):
     d=(q[0]-p[0],q[1]-p[1])
     if last and last!=d:ps.append((g*p[0],g*p[1]))
     last=d
    solutions.append((val+(1 if side=='B' else 0),side,ps+[B]));break
   if val>cost[pt]:continue
   for dx,dy in [(1,0),(-1,0),(0,1),(0,-1),(1,1),(1,-1),(-1,1),(-1,-1)]:
    u,v=q=pt[0]+dx,pt[1]+dy
    if q in bad or not (-49<g*u<49 and -44<g*v<32.3) or not(min(a[0],b[0])-46<u<max(a[0],b[0])+46 and min(a[1],b[1])-46<v<max(a[1],b[1])+46):continue
    c=val+math.hypot(dx,dy)+(0 if old==(dx,dy) else 3)
    if c>=cost.get(q,1e8):continue
    cost[q]=c;prev[q]=pt
    heapq.heappush(Q,(c+math.dist(q,b),c,q,(dx,dy)))
 if not solutions:raise RuntimeError(('Cannot route',n,A,B))
 v,side,ps=min(solutions);line(n,side,ps,w);print(n,side,round(v*g,1))
for r,ns in [('J4',dac),('J5',piezo),('J3',panel)]:
 for j,n in sorted(enumerate(ns,1),key=lambda j:j[1]!=W):
  if n in [V,G]:continue
  route(n,points['U1',next(i for i,v in nets.items() if v==n)],points[r,j],.26 if n==W else .2)
pcb.append(f'(gr_rect(start {pos(-52,-45)})(end {pos(52,33)})(stroke(width .05)(type default))(fill none)(layer "Edge.Cuts"))')
for n,l in [(G,'In1'),(V,'In2')]:
 pcb.append(f'''(zone(net "{n}")(net_name "{n}")(layer "{l}.Cu")(hatch edge 0.5)
 (connect_pads yes(clearance .25))(min_thickness .2)(fill yes(thermal_gap .3)(thermal_bridge_width .3))
 (polygon(pts(xy 98 55)(xy 202 55)(xy 202 133)(xy 98 133))))''')
board='\n'.join(pcb).replace('(net "','(net "/').replace('(net_name "','(net_name "/').replace('"/unconnected-','"unconnected-')
allnets=sorted(set(re.findall(r'\(net "([^"]+)"\)',board)))
lst=''
for j,n in enumerate(allnets,1):
 board=board.replace(f'(net "{n}")',f'(net {j} "{n}")')
 board=board.replace(f'(net {j} "{n}")(net_name',f'(net {j})(net_name')
 lst+=f'(net {j} "{n}")'
board=re.sub(r'\(net (\d+) "[^"]+"\)\)',r'(net \1))',board)
(P/(name+'.kicad_pcb')).write_text('''(kicad_pcb(version 20240108)(generator pcbnew)(general(thickness 1.6))(paper "A4")
(layers(0 "F.Cu" signal)(1 "In1.Cu" power)(2 "In2.Cu" power)(31 "B.Cu" signal)
(34 "B.Paste" user)(35 "F.Paste" user)(36 "B.SilkS" user "B.Silkscreen")(37 "F.SilkS" user "F.Silkscreen")(38 "B.Mask" user)(39 "F.Mask" user)(44 "Edge.Cuts" user)(46 "B.CrtYd" user "B.Courtyard")(47 "F.CrtYd" user "F.Courtyard")(48 "B.Fab" user)(49 "F.Fab" user))
(setup(pad_to_mask_clearance 0))'''+lst+board+')',encoding='utf8')
