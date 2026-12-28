import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { mkdtempSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import { analyze } from '../tools/input-trace/timing.mjs';

const [exe, root] = process.argv.slice(2);
const dir = mkdtempSync(join(root, 'timing-'));
const old = join(dir,'runtime.jsonl'), file = join(dir,'timing.jsonl');
execFileSync(exe,[old,file],{stdio:'inherit'});
const read = path => readFileSync(path,'utf8').trim().split(/\r?\n/).map(s => JSON.parse(s));
const rows = read(file), legacy = read(old);
const report = JSON.parse(execFileSync(process.execPath,['tools/input-trace/timing.mjs',file],{encoding:'utf8'}));
assert.equal(report.complete,true);
assert.equal(report.failedFrames,'1');
assert.equal(report.rawToReceive.missing.unknownClock,3);
assert.equal(report.receiveToConsume.valid,3);
assert.equal(report.consumeToAccept.valid,2);
assert.equal(report.consumeToAccept.missing.rejected,1);
assert.equal(report.receiveToPreview.missing.disabled,3);
assert.deepEqual(report.acceptToResult.missing,{noVisual:1,noHit:1,rejected:1});
assert.deepEqual(report.segments.map(s => s.valid),[4,2]);
assert.equal(rows.length,legacy.length);
assert.throws(() => analyze(legacy),/TraceUnsupportedVersion/);
for (const [i,r] of rows.entries()) {
  const l = legacy[i];
  assert.equal(r.kind,l.kind);
  if (r.kind === 'input') {
    assert.equal(r.correctedSongTime,r.mappedSongTime);
    assert.equal(r.acceptedHostTime !== null,r.disposition === 'accepted');
    assert(!('hit' in l || 'correctedSongTime' in l || 'acceptedHostTime' in l));
    for (const key of Object.keys(l))
      if (!['receiveHostTime','consumeHostTime'].includes(key)) assert.deepEqual(r[key],l[key]);
  }
  if (r.kind === 'clock') assert.deepEqual(r,l);
}
const header = structuredClone(rows[0]), summary = rows.at(-1);
header.captureConfig.previewEnabled = true;
const stats = (data,tail=summary) => analyze([header,...data,tail],{sharedClock:true});
const base = 900719925474099300n;
const stamp = ms => String(base + BigInt(ms)*1000000n);
const sample = (epoch,h,s) => ({kind:'clock',query:'clockSample',caller:'update',epoch,
  sampleHostTime:stamp(h),sampleSongTime:stamp(s),sampleSuccess:true});
const samples = [];
for (const d of [0,1,-1]) {
  const id = String(d+2);
  samples.push(sample(id,0,0),sample(id,10000,10000+d));
}
const point = (h,s) => sample('4',h,s);
samples.push(point(0,0),point(0,0),{...point(1,1),sampleSuccess:false},
  point(-1,-1),point(1,-1),point(2,0),point(10002,10001),
  {...point(0,0),query:'position'},{...point(0,0),caller:'render'},sample('5',0,0));
const drift = stats(samples).segments;
assert.deepEqual(drift.map(s=>s.ppm).slice(0,3),[0,100,-100]);
assert.deepEqual(drift[3],{epoch:'4',total:7,valid:3,failed:1,duplicate:1,
  hostNonIncreasing:1,songRegression:1,stalled:1,residualMs:-1,
  ppm:-1000000/10002,jitter:{valid:2,p50Ms:1,p95Ms:2,p99Ms:2,maxMs:2}});
assert.equal(drift[4].ppm,null);
assert.equal(drift[4].jitter.maxMs,null);
const input = (id,delta) => {
  const e = {kind:'input',eventSequence:String(id),phase:'DOWN',pointerId:1};
  return [{...e,stage:'receive',rawHostTime:stamp(0),receiveHostTime:stamp(delta)},
    {...e,stage:'terminal',disposition:'accepted',consumeHostTime:stamp(2*delta),
      acceptedHostTime:stamp(3*delta),hit:true}];
};
const timing = (id,metric,t) => ({kind:'timing',eventSequence:String(id),metric,submitHostTime:t});
const data = [];
for (let i=1;i<=100;i++) data.push(...input(i,i),timing(i,'preview',stamp(2*i)),
  timing(i,'result',stamp(4*i)));
const measured = stats(data);
for (const key of ['rawToReceive','receiveToConsume','consumeToAccept','receiveToPreview','acceptToResult'])
  assert.deepEqual(measured[key],{total:100,valid:100,p50Ms:50,p95Ms:95,p99Ms:99,maxMs:100,negative:0,missing:{}});
assert.equal(measured.previewBeforeAccept,100);
const failures = [timing(1,'overflow',null),timing(2,'previewFailed',null),
  timing(3,'previewFailed',null),timing(3,'preview',stamp(2)),timing(3,'resultFailed',null)];
const mixed = stats([...input(1,-1),...input(2,1),...input(3,1),...failures]);
assert.equal(mixed.rawToReceive.negative,1);
assert.equal(mixed.receiveToPreview.valid,1);
assert.deepEqual(mixed.receiveToPreview.missing,{overflow:1,frameFailed:1});
assert.equal(mixed.acceptToResult.missing.frameFailed,1);
assert.equal(stats([]).consumeToAccept.p95Ms,null);
const partial = stats([input(1,1)[0]],{...summary,complete:false,captureDropped:'1'});
assert.equal(partial.receiveToConsume.missing.incomplete,1);
assert.equal(partial.captureDropped,'1');
const cleared = {...input(5,1)[1],disposition:'cleared',acceptedHostTime:null,hit:null};
const afterClear = stats([input(5,1)[0],cleared]);
assert.equal(afterClear.receiveToPreview.missing.cleared,1);
assert.equal(afterClear.consumeToAccept.missing.cleared,1);
assert.equal(stats([input(6,1)[0]]).receiveToConsume.missing.pending,1);
const precise = sample('6',0,0);
const oneNs = {...precise,sampleHostTime:String(base+1n),sampleSongTime:String(base+2n)};
assert.equal(stats([precise,oneNs]).segments[0].ppm,1000000);
assert.throws(()=>stats([timing(4,'preview',stamp(1))]),/TraceMissingReference/);
assert.throws(()=>stats([...input(1,1),...input(1,1)]),/TraceInvalidValue/);
console.log('S2 timing PASS',dir);
