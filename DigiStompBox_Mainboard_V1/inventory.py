"""Verify the firmware allocation against KiCad's XML export, then publish the lists."""
import csv
from pathlib import Path
import re
import xml.etree.ElementTree as ET

base = Path(__file__).resolve().parent
src = base.parent/'Prototype_2_STM32F405/audio_latency/src/h743'
tree = ET.parse(base/'build/net.xml')
nets = {(a.get('ref'), int(a.get('pin'))): net.get('name').lstrip('/')
        for net in tree.findall('nets/net') for a in net.findall('node')}
pins = dict(re.findall(r'\b(\w+)\s*=\s*(P[A-E]\d+)\b', (src/'board.h').read_text()))
assert len(pins) == len(set(pins.values())), 'GPIO allocated twice'
roles = {pin:role for role,pin in pins.items()}
def verify(ref, signals):
    for i,role in enumerate(signals.split(),1):
        assert nets[ref,i] == pins.get(role,role), (ref,i,role,nets[ref,i])
verify('J3','3V3 GND scl sda encA encB push ok back')
verify('J4','GND bck din ws GND 5V')
verify('J5','3V3 GND piezo')
assert nets['J2',38]==pins['remote']=='PD10' and nets['J2',37]=='GND'
assert len({int(pins[x][2:]) for x in ('piezo','remote')})==2
for names,expected in [
    ('sdCK sdCMD d0 d1 d2 d3','PC12 PD2 PC8 PC9 PC10 PC11'),
    ('flashCS flashCK flashDO flashDI','PD6 PB3 PD7 PB4'),
    ('qCS qCK q0 q1 q2 q3','PB6 PB2 PD11 PD12 PE2 PD13'),
    ('tftBL tftCS tftCK tftDC tftDO','PE10 PE11 PE12 PE13 PE14'),
    ('bck din ws','PB13 PB15 PB12'), ('encA encB','PE0 PE1'), ('key','PC13')]:
    assert [pins[n] for n in names.split()]==expected.split(), names
aux = {a['GPIO']:a for a in csv.DictReader((base/'expansion.csv').open())}
assert set(aux).intersection(roles)==set('PD10 PD8 PD9 PC7 PC6 PD15 PD14'.split())
assert nets['J2',39]==pins['wifiRX']=='PD9' and nets['J2',40]==pins['wifiTX']=='PD8'
for i,pin in enumerate(('PC7','PC6','PD15','PD14')):
    verify(f'J{i+6}',f'fs{i+1} GND')
    assert nets['J2',31+i]==pins[f'fs{i+1}']==pin
reserved={'PA11':'USB D−','PA12':'USB D+','PE3':'LED','PD4':'SD detect / SB2',
          'SWDIO':'PA13 SWDIO','SWCLK':'PA14 SWCLK','NRST':'Reset','VREF+':'Reference',
          'Vbat':'VBAT','GND':'GND','3V3':'3V3','5V':'5V'}
assert not set(reserved).intersection(roles)
rows = list(csv.DictReader((base/'pin-map.csv').open()))
assert len(rows)==92 and set(roles)<=set(r['Name'] for r in rows)
lines = ['# Mainboard V1.1 · nastarekisteri','',
         'U1 ylhäältä, USB-C alhaalla. NC tarkoittaa emolevyllä kytkemätöntä nastaa. Moduulin sisäinen kytkentä voi silti olla käytössä.',
         'J6–J9 ovat FS1–4 (1 = signaali, 2 = GND). J2.31–34 on jaettu niiden kanssa. PD10 on radiotulo, PD8 TX → RX GPIO5, PD9 RX ← RX GPIO6. Kameraliitintä ei käytetä. BOOT0, 25 MHz HSE ja 32,768 kHz LSE on varattu moduulille.',
         '', '[Kaikki komponentit ja nastat CSV-muodossa](components.csv) · [Radiolisäosa](../RemoteTrigger/README.md)',
         '', '| U1 | WeAct | Nasta | Käyttö | Liitin | UP / DN / C |','|---:|---|---|---|---|---|']
for r in rows:
    p=r['Name']
    role=roles.get(p,reserved.get(p,'GPIO'))
    if p=='PD10':role='GPIO / radiotulo'
    assert role!='GPIO' or p in aux,p
    targets=[f'{j}.{i}' for (j,i),n in nets.items() if j.startswith('J') and n==p and p.startswith('P')]
    slots=' / '.join(aux[p][col] for col in ('UP','DOWN','C')) if p in aux else ''
    lines.append(f"| {r['U1']} | {r['WeAct_V1.2_p1']} | {p} | {role} | {', '.join(targets)} | {slots} |")
(base/'PINS.md').write_text('\n'.join(lines)+'\n',encoding='utf8')
with (base/'components.csv').open('w',newline='',encoding='utf8') as f:
    out=csv.writer(f)
    out.writerow(['Assembly','Ref','Part','Fit','Pin','Net','Role'])
    for comp in tree.findall('components/comp'):
        ref=comp.get('ref')
        fit='DNP' if comp.find("property[@name='dnp']") is not None else 'fit'
        for (j,i),net in sorted(nets.items()):
            if j!=ref:continue
            if net.startswith('unconnected-'):net='NC'
            p=rows[i-1]['Name'] if ref=='U1' else net
            out.writerow(['V1.1',ref,comp.findtext('value'),fit,i,net,roles.get(p,reserved.get(p,p))])
    for ref,part,signals in [
        ('U1/U6','microSD','2:PC10 3:PD2 4:3V3 5:PC12 6:GND 7:PC8 8:PC9 1:PC11 CD:PD4/SB2'),
        ('U1/U7','W25Q64 QSPI','1:PB6 2:PD12 3:PE2 4:GND 5:PD11 6:PB2 7:PD13 8:3V3'),
        ('U1/U8','W25Q64 SPI','1:PD6/SB3 2:PB4 3:3V3 4:GND 5:PD7 6:PB3 7:3V3 8:3V3'),
        ('U1/TFT','ST7735','LED:PE10 CS:PE11 SCK:PE12 DC:PE13 MOSI:PE14 RST:NRST VCC:3V3 GND:GND'),
        ('PANEL','SH1106 + EC11','VCC:3V3 GND:GND SCL:PB8 SDA:PB9 TRA:PE0 TRB:PE1 PSH:PB7 CON:PB5 BAK:PD5'),
        ('DAC','PCM5102A','SCK:GND BCK:PB13 DIN:PB15 LCK:PB12 GND:GND VIN:5V L:OUT_L R:OUT_R'),
        ('PZ','LM393','VCC:3V3 GND:GND DO:PA1 IN:piezo'),
        ('RX','ESP32-C3','GPIO4:RX_PULSE GND:J2.37 GPIO5:PD8 GPIO6:PD9 GPIO9:BOOT USB:UPS_5V'),
        ('UPS','Waveshare Solar Power Manager D','USB-C:CHARGE BAT+:BAT_1S BAT-:GND OUT+:UPS_5V OUT-:GND'),
        ('U1/USB','WeAct supply','VBUS:UPS_5V GND:GND'),
        ('FS1','Previous','1:PC7 2:GND'),('FS2','Next','1:PC6 2:GND'),
        ('FS3','Assignable','1:PD15 2:GND'),('FS4','Assignable','1:PD14 2:GND'),
        ('R_RX1','10k','1:RX_PULSE 2:BASE'),('R_RX2','100k','1:BASE 2:J2.37'),
        ('Q_RX','NPN','B:BASE E:J2.37 C:J2.38'),
        ('TX','ESP32-C3','GPIO4:TX_DO GND:TX_GND 3V3:TX_3V3 USB:TX_POWER'),
        ('PZ_TX','LM393','VCC:TX_3V3 GND:TX_GND DO:TX_DO IN:guitar_piezo')]:
        optional=ref in {'RX','TX','R_RX1','R_RX2','Q_RX','PZ_TX'}
        for s in signals.split():
            pin,net=s.split(':')
            out.writerow(['Radio' if optional else 'Module',ref,part,'option' if optional or ref in ('FS3','FS4','UPS') else 'module',pin,net,roles.get(net,'')])
print('Checked 92 U1 pins, 39 auxiliary GPIOs, radio and peripheral assignments.')
