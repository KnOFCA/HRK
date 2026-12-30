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

def verify(trace):
    run = trace.stem
    replay, expected = trace.with_suffix('.replay'), trace.with_suffix('.json')
    device = json.loads(expected.read_bytes())
    rows = [json.loads(line) for line in trace.read_bytes().splitlines()]
    summary = rows[-1]
    assert rows[0]['runId'] == run and summary['complete'] and summary['captureDropped']=='0'
    accepted = [r for r in rows if r.get('disposition')=='accepted']
    policy = rows[0]['captureConfig']['policy']
    hand = policy == 'v0.3.0-gesture'
    spatial = hand or policy == 'v0.2.0-arc'
    multi = spatial or policy == 'v0.1.4-mania'
    module = 'gesture' if hand else 'arc' if spatial else 'mania'
    chart = assets/('gesture_mixed.json' if hand else 'arc_motion.json' if spatial else 'mania_mixed.json' if multi else 'simple_sequence.json')
    audio = assets/('mania_clicks.wav' if multi else 'short_test.wav')
    time_key = ('correctedSongTime' if multi or policy == 'v0.1.3-timing'
                else 'mappedSongTime')
    def encode(e):
        return struct.pack('<qIIff', int(e[time_key]), e['pointerId'], e['rawPhase'],
                           e['position']['x'], e['position']['y'])
    if multi:
        # Follow outcome counts so discarded branches do not leak into the comparison.
        records = []
        for row in rows:
            if row.get('disposition') == 'accepted':
                records.append(bytes(4) + encode(row))
            if row.get('phase') == 'outcome':
                count, last = int(row['committedRecords']), int(row['lastInterrupt'])
                del records[count:]
                if count and last == count:
                    records[last-1:] = [struct.pack('<Iq16x', 1, int(row['interruptTime']))]
                assert len(records) == count
        assert replay.read_bytes()[32:] == b''.join(records)
        assert len(records) == int(device['committedRecords'])
    else:
        assert replay.read_bytes()[32:] == b''.join(map(encode, accepted))
    head = subprocess.check_output([args.bin/'hrk_headless', *(['--replay',module] if multi else []),
                                    chart, audio, replay])
    if multi and int(device['watermark']) < 8_000_000_000:
        # CLI plays to EOF. The matrix below stops exactly at the captured watermark.
        assert json.loads(head)['judgments'][:len(device['judgments'])] == device['judgments']
    else:
        assert json.loads(head)=={k:v for k,v in device.items() if k not in ('watermark','committedRecords','reasons')}
    matrix = subprocess.check_output([args.bin/'hrk_replay_matrix',chart,audio,replay,expected,
                                      *([module] if multi else [])],text=True)
    def trial(_):
        with tempfile.TemporaryDirectory() as folder:
            result = Path(folder)/'result.json'
            subprocess.run([args.bin/'hrk_trace','replay','--trace',trace,'--chart',chart,
                            '--audio',audio,'--out',result],check=True)
            return json.loads(result.read_bytes())
    first = trial(0)
    if spatial:
        assert first['reasons'] == device['reasons']
    if multi:
        assert all(first[k] == device[k] for k in ('committedRecords','watermark'))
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
