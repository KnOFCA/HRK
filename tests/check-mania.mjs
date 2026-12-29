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
