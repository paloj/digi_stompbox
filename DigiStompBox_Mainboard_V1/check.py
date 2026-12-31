"""Read back KiCad XML, independently of the generator. Run after the CLI checks."""
import csv,xml.etree.ElementTree as ET
from pathlib import Path
base=Path(__file__).resolve().parent
tree=ET.parse(base/'build/net.xml')
nets={(node.get('ref'),node.get('pin')):n.get('name').lstrip('/') for n in tree.findall('nets/net') for node in n.findall('node')}
dnp={c.get('ref') for c in tree.findall('components/comp') if c.find("property[@name='dnp']") is not None}
def check(ref,pins):
 for i,net in enumerate(pins.split(),1):
  assert nets[ref,str(i)]==net,(ref,i,net)
check('J3','3V3 GND PB8 PB9 PE0 PE1 PB7 PB5 PD5')
check('J4','GND PB13 PB15 PB12 GND 5V')
check('J5','3V3 GND PA1')
exp=list(csv.DictReader((base/'expansion.csv').open()))
assert len({r['GPIO'] for r in exp})==39
for r in exp:
 signal=r['GPIO']
 assert nets['U1',r['U1']]==nets[r['Header'],r['Pin']]==signal
 for col,rail in [('UP','3V3'),('DOWN','GND'),('C','GND')]:
  ref=r[col]
  assert ref in dnp and {nets[ref,'1'],nets[ref,'2']}=={rail,signal},ref
assert len(dnp)==121 and {'J8','J9'}<=dnp and not {'J6','J7'}&dnp
for r in csv.DictReader((base/'pin-map.csv').open()):
 n=nets['U1',r['U1']]
 assert r['Net']==('NC' if n.startswith('unconnected-') else n)
assert sum(k=='U1' for k,i in nets)==92
for filename,required in [('erc',['Errors 0  Warnings 0']),('drc',['0 DRC violations','0 unconnected pads','0 Footprint errors'])]:
 report=(base/'build'/(filename+'.txt')).read_text(encoding='utf8')
 for token in required:assert token in report,token
print('PASS: 92 pads, 39 GPIO paths, 117 DNP networks, panel, DAC, piezo, ERC and DRC.')
