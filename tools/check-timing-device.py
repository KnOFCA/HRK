"""Verify first-frame feedback and switch isolation on a complete timing Play trace."""
import argparse
import json
import math
from pathlib import Path
import subprocess
import tempfile

def verify_segments(rows, report):
    """Recompute segment endpoints and nearest ranks independently in integer ns."""
    groups = {}
    for r in rows:
        if r.get('query')=='clockSample' and r['caller']=='update':
            groups.setdefault(r['epoch'], []).append(r)
    assert len(groups)==len(report['segments'])
    for (epoch, samples), segment in zip(groups.items(), report['segments']):
        assert segment['epoch']==epoch and len(samples)==segment['total']
        counts = dict(failed=0,duplicate=0,hostNonIncreasing=0,songRegression=0,stalled=0)
        good = []
        for sample in samples:
            if not sample['sampleSuccess']:
                counts['failed'] += 1
                continue
            h,s = int(sample['sampleHostTime']),int(sample['sampleSongTime'])
            if good:
                last_h,last_s = good[-1]
                if (h,s)==good[-1]:
                    counts['duplicate'] += 1
                    continue
                if h<=last_h:
                    counts['hostNonIncreasing'] += 1
                    continue
                if s<last_s:
                    counts['songRegression'] += 1
                    continue
                counts['stalled'] += int(s==last_s)
            good.append((h,s))
        assert all(segment[k]==v for k,v in counts.items()) and len(good)==segment['valid']
        if len(good)<2:
            assert segment['ppm'] is None and segment['jitter']['maxMs'] is None
            continue
        residuals = [s-good[0][1]-(h-good[0][0]) for h,s in good]
        ppm = residuals[-1]*1000000/(good[-1][0]-good[0][0])
        assert math.isclose(ppm,segment['ppm'],abs_tol=1e-9)
        assert segment['residualMs']==residuals[-1]/1e6
        changes = sorted(abs(a-b) for a,b in zip(residuals,residuals[1:]))
        for k,p in [('p50Ms',50),('p95Ms',95),('p99Ms',99),('maxMs',100)]:
            assert segment['jitter'][k]==changes[(len(changes)*p-1)//100]/1e6
        segment['firstDeltaMs'] = residuals[1]/1e6
    for name in ['rawToReceive','receiveToConsume','consumeToAccept','receiveToPreview','acceptToResult']:
        d = report[name]
        assert d['total']==d['valid']+d['negative']+sum(d['missing'].values())

def verify(path, binary):
    rows = [json.loads(line) for line in path.read_bytes().splitlines()]
    config = rows[0]['captureConfig']
    assert config['policy'] == 'v0.1.3-timing' and rows[-1]['complete']
    assert rows[-1]['captureDropped'] == '0'
    pending, submitted, overflow = set(), set(), set()
    frame = None
    eligible = 0
    first = 0
    for r in rows:
        kind = r['kind']
        if kind == 'input' and r['phase'] == 'DOWN':
            key = r['eventSequence']
            if r['stage'] == 'session_enqueue' and config['previewEnabled']:
                pending.add(key)
            if r['disposition'] in ('rejected','cleared'):
                pending.discard(key)
        if kind == 'runtime' and r['phase'] == 'outcome' and r['state'] != 'Playing':
            pending.clear()
        if kind == 'control' and r['operation'] == 'seek' and r['boundary']=='end' and r['result']=='Ok':
            pending.clear()
        if kind == 'control' and r['operation']=='render':
            if r['boundary']=='begin':
                frame = set()
                drawn = False
            else:
                # The renderer reads position exactly once after a successful begin in Playing.
                if drawn and pending:
                    assert frame == pending, (r['recordSequence'], frame, pending)
                    eligible += len(pending)
                    first += len(frame)
                    pending.clear()
                frame = None
        if kind == 'clock' and r['caller']=='render' and r['query']=='position':
            drawn = True
        if kind == 'timing':
            key = r['eventSequence']
            if r['metric']=='overflow':
                pending.remove(key)
                overflow.add(key)
            if r['metric']=='preview':
                assert frame is not None and key in pending and key not in submitted
                submitted.add(key)
                frame.add(key)
    assert not pending and not overflow and rows[-1]['failedFrames']=='0'
    assert len(submitted)==first
    assets = Path('src/app/harmony/entry/src/main/resources/rawfile')
    with tempfile.TemporaryDirectory() as tmp:
        def play(name, source):
            result = Path(tmp)/(name+'.json')
            subprocess.run([binary/'hrk_trace','replay','--trace',source,
                            '--chart',assets/'simple_sequence.json','--audio',assets/'short_test.wav',
                            '--out',result],check=True)
            return json.loads(result.read_bytes())
        original = play('original',path)
        # Remove observations, maintaining all references to the unmodified schedule.
        reduced = [r for r in rows if r['kind'] != 'timing']
        remap = {r['recordSequence']:str(i) for i,r in enumerate(reduced,1)}
        seq = 0
        for r in reduced:
            r['recordSequence'] = remap[r['recordSequence']]
            if r.get('source') == 'session':
                seq += 1
                r['sourceSequence'] = str(seq)
            for field in ['mappingSampleSequence','controlSequence']:
                if r.get(field):
                    r[field] = remap[r[field]]
        config['previewEnabled'] = not config['previewEnabled']
        variant = Path(tmp)/'switched.jsonl'
        variant.write_text(''.join(json.dumps(r,separators=(',',':'))+'\n' for r in reduced),encoding='utf8')
        assert play('switched',variant) == original
    report = json.loads(subprocess.check_output(['node','tools/input-trace/timing.mjs',path]))
    verify_segments(rows,report)
    report.update(firstFrame=first,eligible=eligible,sameSchedule=True)
    path.with_suffix('.timing.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8')
    print(path.stem,first,report['previewBeforeAccept'],report['receiveToPreview'],flush=True)

if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('traces',type=Path,nargs='+')
    parser.add_argument('--bin',type=Path,default=Path('build/host/Release'))
    args=parser.parse_args()
    for trace in args.traces:
        if trace.stem.startswith('baseline-'):
            rows = [json.loads(line) for line in trace.read_bytes().splitlines()]
            report = json.loads(subprocess.check_output(['node','tools/input-trace/timing.mjs',trace]))
            assert report['complete'] and report['captureDropped']=='0'
            verify_segments(rows,report)
            trace.with_suffix('.timing.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8')
        else:
            verify(trace,args.bin)
