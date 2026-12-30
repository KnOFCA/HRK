import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {mkdtempSync, readFileSync, writeFileSync} from 'node:fs';
import {gunzipSync} from 'node:zlib';
import {join} from 'node:path';

const [integration, trace, headless, build] = process.argv.slice(2);
// Trace export intentionally refuses to overwrite an existing recording.
const dir = mkdtempSync(join(build, 'mania-s3-'));
console.log(dir);
execFileSync(integration, [dir], {stdio: 'inherit'});
const chart = 'tests/data/charts/mania_mixed.json';
const audio = 'src/app/harmony/entry/src/main/resources/rawfile/mania_clicks.wav';
for (const bias of [-30, 0, 30]) {
  const spatial = join(dir, 'arc-' + bias);
  const motion = 'src/app/harmony/entry/src/main/resources/rawfile/arc_motion.json';
  const replayArc = (input, output) => execFileSync(trace, ['replay', '--trace', input,
    '--chart', motion, '--audio', audio, '--out', output], {stdio:'pipe'});
  replayArc(spatial+'.jsonl', spatial+'.json');
  const summary = JSON.parse(readFileSync(spatial+'.json','utf8'));
  assert.deepEqual(summary.reasons, ['Interrupted']);
  assert.equal(summary.committedRecords, '2');
  assert.equal(summary.watermark, String((1560-Math.max(0,bias))*1e6));
  execFileSync(trace,['compare','--expected',spatial+'.json','--actual',spatial+'.json','--out',spatial+'.diff']);
  const completed=JSON.parse(execFileSync(headless,['--replay','arc',motion,audio,spatial+'.replay']));
  assert.equal(completed.miss,3);
  if(!bias){
    const lines=readFileSync(spatial+'.jsonl','utf8').split('\n');
    for(const [name,mutate] of Object.entries({
      missing:c=>delete c.arc, mixed:c=>c.mania=c.arc, module:c=>c.arc.gameId=2,
      hash:c=>c.arc.chartHash='0', policy:c=>c.policy='v0.1.4-mania'
    })){
      const header=JSON.parse(lines[0]);mutate(header.captureConfig);
      const bad=spatial+name+'.jsonl';
      writeFileSync(bad,[JSON.stringify(header),...lines.slice(1)].join('\n'));
      assert.throws(()=>replayArc(bad,bad+'.result'));
    }
  }
  {
    const spatial = join(dir, 'gesture-' + bias);
    const motion = 'src/app/harmony/entry/src/main/resources/rawfile/gesture_mixed.json';
    const replayGesture = (input, output) => execFileSync(trace, ['replay', '--trace', input,
      '--chart', motion, '--audio', audio, '--out', output], {stdio:'pipe'});
    replayGesture(spatial+'.jsonl', spatial+'.json');
    const summary = JSON.parse(readFileSync(spatial+'.json','utf8'));
    assert.deepEqual(summary.reasons, ['StartTimeout','Interrupted']);
    assert.equal(summary.committedRecords, '13');
    assert.equal(summary.watermark, String((1560-Math.max(0,bias))*1e6));
    execFileSync(trace,['compare','--expected',spatial+'.json','--actual',spatial+'.json','--out',spatial+'.diff']);
    const completed=JSON.parse(execFileSync(headless,['--replay','gesture',motion,audio,spatial+'.replay']));
    assert.equal(completed.miss,8);
    if(!bias){
      const lines=readFileSync(spatial+'.jsonl','utf8').split('\n');
      for(const [name,mutate] of Object.entries({
        missing:c=>delete c.gesture, mixed:c=>c.arc=c.gesture, module:c=>c.gesture.gameId=2,
        hash:c=>c.gesture.chartHash='0', policy:c=>c.policy='v0.1.4-mania'
      })){
        const header=JSON.parse(lines[0]);mutate(header.captureConfig);
        const bad=spatial+name+'.jsonl';
        writeFileSync(bad,[JSON.stringify(header),...lines.slice(1)].join('\n'));
        assert.throws(()=>replayGesture(bad,bad+'.result'));
      }
    }
  }
  const base = join(dir, 'mania-' + bias);
  const result = base + '.json';
  execFileSync(trace, ['replay', '--trace', base + '.jsonl', '--chart', chart,
    '--audio', audio, '--out', result]);
  const prefix = JSON.parse(readFileSync(result, 'utf8'));
  const w = String((1360 - Math.max(0, bias)) * 1e6);
  assert.equal(prefix.watermark, w);
  assert.equal(prefix.committedRecords, '5');
  assert.deepEqual(prefix.interruptions, [{recordSequence: '5', songTime: w}]);
  assert.equal(prefix.score.miss, 2);
  execFileSync(trace, ['compare', '--expected', result, '--actual', result, '--out', base + '.diff']);
  const full = JSON.parse(execFileSync(headless, ['--replay', 'mania', chart, audio, base + '.replay']));
  assert.equal(full.miss, 4);
  assert.deepEqual(full.judgments.map(j => j.id), [2, 3, 4, 1]);
  for (const [i, j] of prefix.judgments.entries()) {
    const actual = full.judgments[i];
    assert.deepEqual(actual, {id: Number(j.entity), type: j.type, targetTime: Number(j.targetTime),
      inputTime: Number(j.inputTime), error: Number(j.error)});
  }
  execFileSync(process.execPath, ['tools/input-trace/timing.mjs', base + '.jsonl']);
}

// Compare every recorded judgment, including the generated timeout timestamps.
const archive = 'evidence/PROD-MANIA/2026-12-29-s4';
for (const id of ['human-first', 'human-2']) {
  const path = join(dir, id + '.replay');
  const bytes = gunzipSync(readFileSync(join(archive, id + '.replay.gz')));
  writeFileSync(path, bytes);
  const {committedRecords, watermark, ...expected} = JSON.parse(
    gunzipSync(readFileSync(join(archive, id + '-result.json.gz'))));
  assert.equal(bytes.readUInt32LE(28), Number(committedRecords));
  const result = JSON.parse(execFileSync(headless, ['--replay', 'mania', chart, audio, path]));
  assert.deepEqual(result, expected);
  assert.equal(result.miss, 4);
  assert.ok(result.judgments.every(j => j.inputTime <= Number(watermark)));
}
