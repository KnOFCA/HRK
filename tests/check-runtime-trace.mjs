import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { mkdtempSync, readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';

const [generator, cli, prefix] = process.argv.slice(2);
const dir = mkdtempSync(prefix + '-');
const assets = ['--chart', 'tests/data/charts/simple_sequence.json', '--audio', 'tests/data/audio/short_test.wav'];
const replay = ['--replay', 'tests/data/replay/mixed.replay'];
const generated = spawnSync(generator, [dir], { encoding: 'utf8' });
assert.equal(generated.status, 0, generated.stderr);
let n = 0;
function run(args, error) {
  const out = join(dir, String(++n) + '.json');
  const command = args[0] === 'minimize' ? args : [...args, '--out', out];
  const result = spawnSync(cli, command, { encoding: 'utf8' });
  if (error) {
    assert.notEqual(result.status, 0, args.join(' '));
    assert.equal(JSON.parse(readFileSync(out)).error, error, result.stderr);
  } else {
    assert.equal(result.status, 0, result.stderr || args.join(' '));
  }
  return out;
}
const file = mode => join(dir, mode + '.jsonl');
for (const mode of ['Play', 'Replay', 'AutoPlay']) {
  const args = ['--trace', file(mode)];
  run(['validate', ...args]);
  run(['validate', ...args, '--eof-policy', 'elapsed']);
  const play = ['replay', ...args, ...assets, ...(mode === 'Replay' ? replay : [])];
  const first = run(play);
  run([...play, '--eof-policy', 'elapsed']);
  const second = run(play);
  const compare = run(['compare', '--expected', first, '--actual', second]);
  assert.equal(JSON.parse(readFileSync(compare)).equal, true);
  const result = JSON.parse(readFileSync(first));
  assert.equal(result.boundaries.at(-1).state, 'Finished');
  if (mode === 'Play') {
    for (const cause of ['seek','start','resume','pause','clock_stall','eof_timeout','eof_pause']) {
      assert(result.boundaries.some(b => b.faultCause === cause), cause);
    }
    assert(result.boundaries.some(b => b.faultCause === 'eof_timeout' && b.pauseFailed));
  }
  console.log(mode, 'repeat PASS');
}
const args = ['--trace', file('Replay'), ...assets];
run(['replay', ...args], 'TraceAssetMismatch');
run(['replay', ...args, '--replay', 'tests/data/replay/miss.replay'], 'TraceAssetMismatch');
const reduced = join(dir, 'reduced');
const minimize = ['minimize', ...args, '--event', '1', '--out-dir', reduced];
run([...minimize, ...replay]);
run(['replay','--trace',join(reduced,'trace.jsonl'), ...assets, '--replay', join(reduced,'input.replay')]);

const source = readFileSync(file('Replay'), 'utf8').trim().split('\n').map(JSON.parse);
function negative(fn, error, execute = false) {
  const records = structuredClone(source);
  fn(records);
  const path = join(dir, 'bad.jsonl');
  writeFileSync(path, records.map(r => JSON.stringify(r)).join('\n') + '\n');
  run([execute ? 'replay' : 'validate', '--trace', path, ...(execute ? [...assets,...replay] : [])], error);
}
for (const phase of ['baseline','check','outcome','backend']) {
  negative(rows => {
    const i = rows.findIndex(r => phase === 'backend' ? r.method === 'pause' : r.phase === phase);
    rows.splice(i, 1);
    for (const r of rows.slice(i)) {
      r.recordSequence = String(r.recordSequence - 1);
      if (r.sourceSequence) r.sourceSequence = String(r.sourceSequence - 1);
    }
  }, phase === 'backend' ? 'TraceQueryMismatch' : 'TraceIncomplete');
}
negative(rows => {
  const i = rows.findIndex(r => r.phase === 'check');
  const a = rows[i], b = rows[i+1];
  rows[i] = {...b, recordSequence:a.recordSequence,sourceSequence:a.sourceSequence};
  rows[i+1] = {...a,recordSequence:b.recordSequence,sourceSequence:b.sourceSequence};
}, 'TraceQueryMismatch');
negative(r => delete r.find(x => x.mode).mode, 'TraceInvalidSchema');
negative(r => delete r.find(x => x.method).failureStage, 'TraceInvalidSchema');
negative(r => r[0].traceVersion++, 'TraceUnsupportedVersion');
negative(r => r[0].captureConfig.policy = 'unknown', 'TraceUnsupportedVersion');
negative(r => r[0].provenance.policyVersion = 'v0.1.1-reorder', 'TraceUnsupportedVersion');
negative(r => r.find(x => x.phase === 'check').baseSongTime = '1', 'TraceMissingReference');
negative(r => r.find(x => x.mode).replaySha256 = '0'.repeat(64), 'TraceAssetMismatch', true);
negative(r => r.find(x => x.method).method = 'resume', 'TraceQueryMismatch');
negative(r => r.find(x => x.method).retrySafe = true, 'TraceInvalidValue');
negative(r => r.find(x => x.phase === 'outcome').state = 'Created', 'TraceTargetNotReproduced', true);
negative(r => r.find(x => x.phase === 'outcome').extra = 0, 'TraceInvalidSchema');
console.log('runtime schema and Replay assets PASS');
