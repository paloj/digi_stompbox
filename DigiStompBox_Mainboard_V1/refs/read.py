from pathlib import Path
import re,struct
b=Path('refs/pcb/STM32H7xx Core Board/Data').read_bytes()
s=max(Path('refs/sym').rglob('Data'),key=lambda f:f.stat().st_size).read_bytes()
pins={int(n):p.decode() for p,n in re.findall(rb'([ -~]+)[\x01\x02](\d+)\x00\x03\|&\|',s)}
rows=[]
for m in re.finditer(rb'(\d+)\x01\x00\x00\x00\x00\x05\x00\x00\x00\x04\|&\|0',b):
 n=int(m[1]);x,y,w,h,*_,dr=struct.unpack_from('<9i',b,m.end()+22)
 rows.append((n,pins.get(n,'?'),*[round(t*2.54e-6,3) for t in (x,y,w,dr)]))
for a in sorted(rows):print(*a)
