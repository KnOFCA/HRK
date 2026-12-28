"""Verify complete Play traces against device JSON and exact Replay bytes."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import struct
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('traces', type=Path, nargs='+')
parser.add_argument('--bin', type=Path, default=Path('build/host/Release'))
parser.add_argument('--jobs', type=int, default=3)
args = parser.parse_args()
assets = Path('src/app/harmony/entry/src/main/resources/rawfile')
chart, audio = assets/'simple_sequence.json', assets/'short_test.wav'

def verify(trace):
    run = trace.stem
    replay, expected = trace.with_suffix('.replay'), trace.with_suffix('.json')
    device = json.loads(expected.read_bytes())
    rows = [json.loads(line) for line in trace.read_bytes().splitlines()]
    summary = rows[-1]
    assert rows[0]['runId'] == run and summary['complete'] and summary['captureDropped']=='0'
    accepted = [r for r in rows if r.get('disposition')=='accepted']
    time_key = ('correctedSongTime' if rows[0]['captureConfig']['policy'] == 'v0.1.3-timing'
                else 'mappedSongTime')
    assert replay.read_bytes()[32:] == b''.join(struct.pack('<qIIff', int(e[time_key]),
        e['pointerId'], e['rawPhase'], e['position']['x'], e['position']['y']) for e in accepted)
    head = subprocess.check_output([args.bin/'hrk_headless',chart,audio,replay])
    assert json.loads(head)==device
    matrix = subprocess.check_output([args.bin/'hrk_replay_matrix',chart,audio,replay,expected],text=True)
    def trial(_):
        with tempfile.TemporaryDirectory() as folder:
            result = Path(folder)/'result.json'
            subprocess.run([args.bin/'hrk_trace','replay','--trace',trace,'--chart',chart,
                            '--audio',audio,'--out',result],check=True)
            return json.loads(result.read_bytes())
    first = trial(0)
    assert first['score']==dict(value=str(device['score']),perfect=device['perfect'],miss=device['miss'])
    assert first['judgments']==[dict(entity=str(j['id']),type=j['type'],
        **{k:str(j[k]) for k in ('targetTime','inputTime','error')}) for j in device['judgments']]
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for result in pool.map(trial,range(1,100)):
            assert result == first
    report = dict(run=run, repeats=100, matrix=matrix.splitlines(), summary=summary,
        maxPointers=max(len(r['activePointers']) for r in first['boundaries']), score=first['score'],
        late=[r['eventSequence'] for r in first['decisions'] if r['error']=='LateInput'])
    trace.with_suffix('.verified.json').write_text(json.dumps(report,indent=2),encoding='utf8')
    print(json.dumps(report),flush=True)

for path in args.traces:
    verify(path)
