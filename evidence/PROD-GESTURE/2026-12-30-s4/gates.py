import json
from pathlib import Path
p=Path('build/gesture-s4')
s=json.loads((p/'dense.json').read_bytes())
t=json.loads((p/'dense-recomputed.json').read_bytes())
assert s['reasons']==t['reasons'] and len(s['reasons'])==96
assert t['judgments']==[dict(entity=str(j['id']),type=j['type'],**{k:str(j[k]) for k in ('targetTime','inputTime','error')}) for j in s['judgments']]
assert all(t[k]==s[k] for k in ('committedRecords','watermark'))
print('dense schedule PASS')
for f in p.glob('*-summary.json'):
 r=json.loads(f.read_bytes())
 m=r['metrics']
 print(f.name,r['rates'],m['lowestFps'],m['p95Ms'],m['maxGapMs'],len(m['fpsBuckets']))
 assert m['complete'] and m['durationSeconds']>=60 and len(m['fpsBuckets'])==60 and m['lowestFps']==min(m['fpsBuckets'])>=50 and m['p95Ms']<=20 and r['miss']==0
