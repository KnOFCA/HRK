from pathlib import Path
import struct,json
base=Path("build/gesture-s4")
source=Path("evidence/PROD-GESTURE/2026-12-30-s3")
notes=json.loads(Path('tests/data/charts/gesture_mixed.json').read_bytes())['notes']
events=[]
def add(t,i,p,x,y):
 events.append((t,i,p,x/10000,y/10000))
for i in [1,2]:
 sign=1 if i==1 else -1
 add(1000,i,0,5000-sign*3000,5000)
 for t in range(1100,2000,50):
  add(t,9 if i==1 and t>1500 else i,1,5000+sign*6*(t-1500),5000)
 add(2000,9 if i==1 else i,2,5000+sign*3000,5000)
add(1500,9,0,5100,5000)
add(1500,1,2,5000,5000)
for i,n in enumerate(notes[2:],3):
 t,x,y=n['tMs'],n['x'],n['y']
 if i<=6:
  dx,dy=[(-1,0),(1,0),(0,-1),(0,1)][i-3]
  add(t,i,0,x,y)
  add(t+25,i,2,x+dx*1200,y+dy*1200)
 else:
  add(t,11,1,x,y)
events.sort(key=lambda e:e[0])
header=(source/'test.replay').read_bytes()[:28]
(base/'transfer.replay').write_bytes(header+struct.pack('<I',len(events))+b''.join(struct.pack('<IqIIff',0,t*1000000,i,p,x,y) for t,i,p,x,y in events))
expected=json.loads((source/'auto.json').read_bytes())
expected.update(reasons=['Hit']*8,committedRecords=str(len(events)),watermark='8000000000')
(base/'transfer.json').write_text(json.dumps(expected))
