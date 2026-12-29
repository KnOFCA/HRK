// Deterministic 120 BPM metronome for the four-track exercise, 48 kHz PCM.
import {readFileSync,writeFileSync} from 'node:fs';
import {fileURLToPath} from 'node:url';
import assert from 'node:assert/strict';
const root=new URL('../../',import.meta.url);
const raw=new URL('src/app/harmony/entry/src/main/resources/rawfile/',root);
const frames=48000*8;
const wav=Buffer.alloc(44+frames*4);
wav.write('RIFF');wav.writeUInt32LE(wav.length-8,4);wav.write('WAVEfmt ',8);
wav.writeUInt32LE(16,16);wav.writeUInt16LE(1,20);wav.writeUInt16LE(2,22);
wav.writeUInt32LE(48000,24);wav.writeUInt32LE(192000,28);wav.writeUInt16LE(4,32);
wav.writeUInt16LE(16,34);wav.write('data',36);wav.writeUInt32LE(frames*4,40);
// The middle four clicks mark the two holds, tap, release and final tap.
for(let beat=0;beat<8;beat++){
  const active=beat>=2&&beat<=5;
  for(let n=0;n<1440;n++){
    const phase=2*Math.PI*n*(active?990:660)/48000;
    const sample=Math.round((active?10500:6000)*Math.sin(phase)*(1-n/1440));
    const offset=44+(beat*24000+n)*4;
    wav.writeInt16LE(sample,offset);wav.writeInt16LE(sample,offset+2);
  }
}
const chart=readFileSync(new URL('tests/data/charts/mania_mixed.json',root));
for(const [name,data] of [['mania_mixed.json',chart],['mania_clicks.wav',wav]]){
  const path=fileURLToPath(new URL(name,raw));
  if(process.argv.includes('--write'))writeFileSync(path,data);
  else assert.ok(readFileSync(path).equals(data),name+' differs from source');
}
