import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {gunzipSync} from 'node:zlib';
import {createHash} from 'node:crypto';
import {spawnSync} from 'node:child_process';

const [binary, base] = process.argv.slice(2);
const device = 'evidence/PROD-INPUT-RELIABILITY/2026-12-27-task004/device';
fs.mkdirSync(base, {recursive:true});
const dir = fs.mkdtempSync(path.join(base,'run-'));
function unpack(file) {
  const dest = path.join(dir,file);
  fs.writeFileSync(dest,gunzipSync(fs.readFileSync(path.join(device,file+'.gz'))));
  return dest;
}
const audio = unpack('short_test.wav');
for (const [id,count,late] of [['1798346647265',1175,26],['1798346680120',47,0]]) {
  const name = 'human-'+id;
  const run = spawnSync(binary,[unpack(name+'.jsonl'),path.join(device,'simple_sequence.json'),audio],
    {encoding:'utf8',maxBuffer:32*1024*1024});
  assert.equal(run.status,0,run.stderr);
  const [old,current,...rows] = run.stdout.trim().split('\n').map(JSON.parse);
  assert.deepEqual(old,JSON.parse(fs.readFileSync(unpack(name+'.out'))));
  assert.equal(old.decisions.filter(r=>r.error==='LateInput').length,late);
  assert.equal(current.decisions.length,count);
  assert(current.decisions.every(r=>r.disposition==='accepted'));
  assert.deepEqual(current.judgments,old.judgments);
  assert.deepEqual(current.score,old.score);
  const sequence=[], active=new Set(), mapped=new Map();
  let delay=0;
  for (const r of rows) {
    if (r.stage==='map') mapped.set(r.eventSequence,r);
    if (r.disposition==='accepted') {
      sequence.push(r.eventSequence+'@'+r.updateSequence);
      delay=Math.max(delay,r.songNow-mapped.get(r.eventSequence).songNow);
      if(r.phase==='DOWN') active.add(r.pointerId);
      if(['UP','CANCEL'].includes(r.phase)) active.delete(r.pointerId);
    }
    if (r.kind==='update' && r.boundary==='end') {
      if(r.watermarkAfter==='8000000000') active.clear();
      assert.deepEqual(r.activePointers,[...active].sort((a,b)=>a-b));
    }
  }
  const digest=createHash('sha256').update(sequence.join(',')).digest('hex');
  if(late) {
    assert.equal(digest,'734159b7ebc617e4bc004f86a6a069c67aeeb28822a72dc5cbf9693820ec083c');
    assert.equal(delay,50051719);
    assert.equal(current.score.miss,4);
    assert(current.judgments.every(j=>j.error==='50000001'));
  } else assert.deepEqual(old.boundaries.at(-1).activePointers,[0]);
  assert.deepEqual(current.boundaries.at(-1).activePointers,[]);
  fs.writeFileSync(path.join(dir,name+'.derived.json'),JSON.stringify(current));
  console.log(name,{count,late,delay,digest});
}
console.log('Artifacts:',dir);
