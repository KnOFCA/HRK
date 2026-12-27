import gzip,json,struct,shutil
from pathlib import Path
from collections import Counter
root=Path('evidence/PROD-INPUT-RELIABILITY/2026-12-27-task004')
device=Path('build/task004-device/files')
exp=Path('build/task004-exp/results')
def archive(f,name):
    dest=root/name
    dest.parent.mkdir(exist_ok=True,parents=True)
    if f.suffix in ('.jsonl','.out','.wav'):
        dest.with_name(dest.name+'.gz').write_bytes(gzip.compress(f.read_bytes(),mtime=0))
    else:
        shutil.copyfile(f,dest)
def read(f):
    return json.loads(f.read_text())
report={}
for path in sorted(device.glob('*.jsonl')):
    run=path.stem
    rows=list(map(json.loads,path.read_text().splitlines()))
    s=rows[-1]
    assert s['complete'] and s['captureDropped']==s['pendingAtEnd']==s['clearedCount']=='0'
    assert rows[0]['runId']==run
    result=read(path.with_suffix('.out'))
    actual=read(path.with_suffix('.json'))
    assert actual==read(path.with_suffix('.head'))
    assert result['score']==dict(value=str(actual['score']),perfect=actual['perfect'],miss=actual['miss'])
    assert result['judgments']==[dict(entity=str(j['id']),type=j['type'],**{k:str(j[k]) for k in ['targetTime','inputTime','error']}) for j in actual['judgments']]
    events=[x for x in rows if x.get('stage')=='terminal']
    accepted=[x for x in events if x['disposition']=='accepted']
    replay=path.with_suffix('.replay').read_bytes()[32:]
    assert replay==b''.join(struct.pack('<qIIff',int(e['mappedSongTime']),e['pointerId'],e['rawPhase'],e['position']['x'],e['position']['y']) for e in accepted)
    seen=set()
    rejects=[]
    repeated=0
    last=None
    for e in events:
        key=(e['pointerId'],e['phase'],e['rawHostTime'],str(e['position']))
        repeated+=key in seen
        if e['error']=='LateInput':
            assert key not in seen and e['phase']=='MOVE' and e['reason']=='before_watermark'
            assert e['watermarkBefore']==last['mappedSongTime'] and last['batchSequence']!=e['batchSequence']
            delta=lambda a,b,k:int(a[k])-int(b[k])
            rejects.append(dict(event=e['eventSequence'],previousAccepted=last['eventSequence'],batch=e['batchSequence'],pointer=e['pointerId'],sameSample=e['mappingSampleSequence']==last['mappingSampleSequence'],rawDeltaNs=delta(e,last,'rawHostTime'),mappedDeltaNs=delta(e,last,'mappedSongTime'),deliveryNs=int(e['receiveHostTime'])-int(e['rawHostTime']),queueNs=int(e['consumeHostTime'])-int(e['receiveHostTime'])))
        else:
            last=e
        seen.add(key)
    report[run]=dict(summary=s,score=result['score'],boundaries=len(result['boundaries']),final=result['boundaries'][-1],repeated=repeated,rejections=rejects)
    if rejects:
        assert len(rejects)==26
        late={x['event'] for x in rejects}
        for name,expected in [('raw',{'735'}),('sample',late-{'735'}),('both',set()),('minus-one',late)]:
            ctrl=read(exp/(name+'.json'))
            assert {x['eventSequence'] for x in ctrl['decisions'] if x['error']=='LateInput'}==expected
            assert [x['eventSequence'] for x in ctrl['decisions']]==[x['eventSequence'] for x in result['decisions']]
            assert all(ctrl[k]==result[k] for k in result if k!='decisions')
            assert all(x['disposition']=='accepted' for x in ctrl['decisions'] if x['eventSequence'] not in expected)
    for f in device.glob(run+'.*'):archive(f,'device/'+f.name)
    print(run,len(events),len(accepted),len(result['boundaries']),len(rejects))
for f in exp.rglob('*'):
    if f.is_file() and f.suffix!='.wav':archive(f,'controls/'+f.relative_to(exp).as_posix())
for f in Path('build/capture-it15k77a/entry/src/main/resources/rawfile').glob('*'):
    if f.name in ['simple_sequence.json','short_test.wav']:archive(f,'device/'+f.name)
for f in ['task004-exp/experiment.cpp','task004-exp/CMakeLists.txt','task004-exp/run.log','task004-life.py','task004-life.log','task004-release.log','task004-retry.log','task004-injected.log']:
    archive(Path('build')/f,'controls/'+Path(f).name)
(root/'analysis.json').write_text(json.dumps(report,indent=2)+'\n',newline='\n')

