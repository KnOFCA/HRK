"""Verify TASK-007 baseline outputs and summarize the observed health checks."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile


def inspect_clock(rows):
    segments = []
    operation = None
    requests = []
    for row in rows:
        if row['kind'] == 'control' and row['boundary'] == 'begin':
            operation = row['operation']
            if operation == 'request_120hz':
                # Platform records precede Session records in the export.
                # Compare timestamps instead of their positions in the file.
                when = int(row['hostTime'])
                held = set()
                for event in rows:
                    if event.get('stage') != 'receive' or int(event['receiveHostTime']) > when:
                        continue
                    if event['phase'] == 'DOWN':
                        held.add(event['pointerId'])
                    elif event['phase'] in ('UP', 'CANCEL'):
                        held.discard(event['pointerId'])
                requests.append(dict(timeNs=when, held=len(held)))
            started = int(row['hostTime'])
        if row.get('operation') == 'request_120hz' and row['boundary'] == 'end':
            requests[-1]['result'] = row['result']
        if row['kind'] != 'runtime':
            continue
        if row['phase'] == 'baseline':
            base = int(row['hostTime'])
            segments.append(dict(operation=operation, controlMs=(base-started)/1e6,
                                 checks=0, waits=0, maxWaitMs=0, firstAdvanceMs=None))
        elif row['phase'] == 'check':
            seg = segments[-1]
            seg['checks'] += 1
            now = int(row['hostTime'])
            if row['decision'] == 'wait':
                seg['waits'] += 1
                seg['maxWaitMs'] = max(seg['maxWaitMs'], (now-int(row['baseHostTime']))/1e6)
            if row['decision'] == 'progress' and seg['firstAdvanceMs'] is None:
                seg['firstAdvanceMs'] = (now-base)/1e6
            assert row['decision'] != 'stall'
        elif row['phase'] == 'outcome':
            assert row['faultCause'] == 'none' and not row['pauseFailed']
    assert segments and all(seg['checks'] for seg in segments)
    return dict(segments=segments, requests=requests)


def check_window(rows, metrics):
    # Independently reconstruct the fixed window using original VSync timestamps.
    index = next(i for i, r in enumerate(rows) if r.get('operation') == 'measure')
    command = int(rows[index]['hostTime'])
    frames = [int(r['hostTime']) for r in rows[index:]
              if r.get('operation') == 'render' and r['boundary'] == 'begin']
    lead = (command - frames[0])/1e6
    if 'preStartFrames' in metrics:
        stale = metrics['preStartFrames']
        # The command timestamp precedes arming by the dispatch time.
        # maxLeadMs is rounded by the native JSON writer.
        assert frames[stale] >= command
        if stale:
            assert metrics['maxLeadMs'] + .001 >= lead
        # Only the first interval depends on the exact arm time.
        samples = frames[stale:stale+metrics['intervals']]
    else:
        samples = frames[:metrics['intervals']+1]
    gaps = [(b-a)/1e6 for a,b in zip(samples,samples[1:])]
    assert max(gaps) <= metrics['maxGapMs'] + .001
    return dict(commandNs=command, firstVsyncNs=frames[0], nextVsyncNs=frames[1],
                firstLeadMs=round(lead,6), maxBetweenFramesMs=round(max(gaps),6))


def analyze(folder, binary, gate):
    assets = Path('src/app/harmony/entry/src/main/resources/rawfile')
    chart, audio = assets/'performance.json', assets/'performance.wav'
    results = {}
    for path in sorted(folder.glob('baseline-*.metrics.json')):
        run = path.name.split('.')[0]
        _, flag, hz, _ = run.split('-')
        metrics = json.loads(path.read_bytes())
        assert metrics['complete'] and metrics['durationSeconds'] >= 60
        assert len(metrics['fpsBuckets']) == 60
        assert metrics['lowestFps'] == min(metrics['fpsBuckets'])
        assert sum(metrics['fpsBuckets'])+1 == metrics['intervals']
        log = (folder/f'run-{flag}-{hz}.log').read_text(encoding='utf8')
        assert run in log and 'install bundle successfully' in log
        actual = list(map(int, re.findall(r'activeMode:.*refreshRate=(\d+)', log)))
        assert len(actual) >= 4
        expected = json.loads((folder/f'{run}.json').read_bytes())
        replay = folder/f'{run}.replay'
        headless = subprocess.check_output([binary/'hrk_headless', chart, audio, replay])
        assert json.loads(headless) == expected and expected['perfect'] == 124 and not expected['miss']
        result = dict(activeHz=actual, replaySha256=hashlib.sha256(replay.read_bytes()).hexdigest(),
                      perfect=expected['perfect'], miss=expected['miss'], score=expected['score'],
                      metrics=metrics, meets60=metrics['p95Ms'] <= 20 and metrics['lowestFps'] >= 50)
        result['callbackFps'] = round(metrics['intervals']/metrics['durationSeconds'], 3)
        if flag == 'on':
            trace = folder/f'{run}.jsonl'
            rows = [json.loads(line) for line in trace.read_bytes().splitlines()]
            assert rows[-1]['complete'] and rows[-1]['captureDropped'] == '0'
            result.update(inspect_clock(rows))
            result['window'] = check_window(rows, metrics)
            if hz != '60':
                assert len(result['requests']) == 1 and result['requests'][0]['result'] == 'Ok'
            with tempfile.TemporaryDirectory() as scratch:
                output = Path(scratch)/'actual.json'
                subprocess.run([binary/'hrk_trace', 'replay', '--trace', trace, '--chart', chart,
                                '--audio', audio, '--out', output], check=True)
                offline = json.loads(output.read_bytes())
                assert offline['boundaries'][-1]['state'] == 'Finished'
                assert int(offline['score']['value']) == expected['score']
                assert offline['judgments'] == [
                    dict(entity=str(j['id']), type=j['type'],
                         **{k:str(j[k]) for k in ('targetTime','inputTime','error')})
                    for j in expected['judgments']]
            result['captureDropped'] = 0
        results[run] = result
        print(run, actual, metrics['lowestFps'], metrics['p95Ms'], metrics['maxGapMs'], flush=True)
    assert results and len({v['replaySha256'] for v in results.values()}) == 1
    if gate:
        assert {tuple(key.split('-')[1:3]) for key in results} == {
            (flag,hz) for flag in ('on','off') for hz in ('30','60','90','120')}
        assert all(v['meets60'] and set(v['activeHz']) == {60}
                   for k,v in results.items() if k.split('-')[2]=='60')
    for trace in folder.glob('injected-*.jsonl'):
        rows = [json.loads(line) for line in trace.read_bytes().splitlines()]
        assert rows[-1]['complete'] and rows[-1]['captureDropped'] == '0'
        report = inspect_clock(rows)
        report['controls'] = [dict(operation=r['operation'],result=r['result'], hostTime=r['hostTime'])
                              for r in rows if r['kind']=='control' and r['boundary']=='end'
                              and r['operation'] not in ('render','status')]
        report['summary'] = rows[-1]
        results[trace.stem] = report
    if gate:
        switch = (folder/'timer-switch.log').read_text(encoding='utf8')
        run = re.search(r'injected-\d+', switch).group()
        assert 'refreshRate=120' in switch
        assert any(r['result']=='Ok' and r['held']>=2 for r in results[run]['requests'])
        summary = results[run]['summary']
        assert int(summary['acceptedCount'])>0 and summary['ingressCount']==summary['acceptedCount']
        life = (folder/'after-life.log').read_text(encoding='utf8')
        run = re.search(r'injected-\d+', life).group()
        ops = [c['operation'] for c in results[run]['controls'] if c['result']=='Ok']
        assert {'pause','resume','seek','background','surface_destroy',
                'surface_create','surface_resize'}.issubset(ops)
        assert results[run]['summary']['acceptedCount']=='4'
    (folder/'runtime-report.json').write_text(json.dumps(results,indent=2)+'\n', encoding='utf8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    parser.add_argument('--bin', type=Path, default=Path('build/host/Release'))
    parser.add_argument('--gate', action='store_true', help='require all eight runs and enforce 60 FPS')
    args = parser.parse_args()
    analyze(args.folder, args.bin, args.gate)
