"""Reconstruct the two opening slides in the Gesture exercise from accepted samples."""
import json, math, struct, sys
from pathlib import Path
def quantize(v):
    return math.floor(struct.unpack('<f',struct.pack('<f',v))[0]*10000+.5)
def sq(p,q):
    return sum((a-b)**2 for a,b in zip(p,q))
def assess(path):
    with path.open(encoding='utf8') as f:
        header=json.loads(next(f))
        records=list(map(json.loads,f))
    assert header['provenance']['origin']=='human' and header['captureConfig']['gesture']['chartHash']=='7274366120171781736'
    assert records[-1]['complete'] and records[-1]['captureDropped']=='0'
    result=json.loads(path.with_suffix('.json').read_bytes())
    terminals={j['id']:dict(time=j['inputTime'],reason=r) for j,r in zip(result['judgments'],result['reasons'])}
    assert set(terminals)==set(range(1,9))
    holds={}
    swaps=[]
    contacts=[]
    last={}
    for e in records:
        if e.get('disposition')!='accepted':continue
        t=int(e['correctedSongTime'])
        if t>2050000000:break
        pid=e['pointerId']
        phase=e['phase']
        p=[quantize(e['position'][k]) for k in 'xy']
        if phase!='MOVE':contacts.append([t,pid,phase,*p])
        holds={i:h for i,h in holds.items() if terminals[i]['time']>t}
        bound=next((i for i in holds if holds[i][0]==pid),None)
        if bound:
            if phase=='MOVE':holds[bound]=(pid,p)
            if phase in ('UP','CANCEL'):del holds[bound]
        elif phase=='DOWN':
            starts=[i for i in (1,2) if i not in holds and 950000000<=t<=1050000000 and sq(p,[2000 if i==1 else 8000,5000])<=640000]
            if starts:holds[starts[0]]=(pid,p)
            elif 1050000000<=t<1950000000:
                choices=[]
                for i,(old,pos) in holds.items():
                    dt=t-1000000000
                    x=(2000*1000000000+6000*dt+500000000)//1000000000 if i==1 else (8000*1000000000-6000*dt+500000000)//1000000000
                    if last.get(i)!=t and max(sq(p,[x,5000]),sq(pos,[x,5000]))<=640000:
                        choices.append((sq(p,[x,5000]),i))
                if choices:
                    _,i=min(choices)
                    swaps.append(dict(timeNs=t,slide=i,oldId=holds[i][0],newId=pid))
                    holds[i]=(pid,p)
                    last[i]=t
    return dict(run=path.stem,contacts=contacts,transfers=swaps,terminals=terminals,accepted=records[-1]['acceptedCount'],perfect=result['perfect'],miss=result['miss'])
if __name__=='__main__':
    for name in sys.argv[1:]:
        p=Path(name)
        report=assess(p)
        print(report['run'],report['transfers'],report['contacts'],report['perfect'])
        p.with_suffix('.ownership.json').write_text(json.dumps(report,indent=2))

