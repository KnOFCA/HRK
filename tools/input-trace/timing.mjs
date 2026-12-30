// Statistical reader only. Never use measured host intervals to drive replay.
import { readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';

function ns(value) {
  if (typeof value !== 'string' || !/^-?(0|[1-9]\d{0,18})$/.test(value))
    throw Error('TraceInvalidSchema: expected decimal ns');
  const n = BigInt(value);
  if (BigInt.asIntN(64, n) !== n) throw Error('TraceInvalidValue: ns');
  return n;
}
const ms = n => Number(n) / 1e6;

function distribution(values) {
  values.sort((a,b) => a < b ? -1 : a > b ? 1 : 0);
  const valid = values.length;
  const p = percentile => valid ? ms(values[Math.ceil(valid * percentile / 100) - 1]) : null;
  return { valid, p50Ms:p(50), p95Ms:p(95), p99Ms:p(99), maxMs:p(100) };
}

function drift(epoch, samples) {
  const counts = { failed:0, duplicate:0, hostNonIncreasing:0, songRegression:0, stalled:0 };
  const jitter = [];
  let first, last, residual = 0n, valid = 0;
  for (const r of samples) {
    if (r.sampleSuccess === false) { counts.failed++; continue; }
    if (r.sampleSuccess !== true) throw Error('TraceInvalidSchema: sampleSuccess');
    const h = ns(r.sampleHostTime), s = ns(r.sampleSongTime);
    if (last) {
      if (h === last.h && s === last.s) { counts.duplicate++; continue; }
      if (h <= last.h) { counts.hostNonIncreasing++; continue; }
      if (s < last.s) { counts.songRegression++; continue; }
      if (s === last.s) counts.stalled++;
      const delta = (s - last.s) - (h - last.h);
      jitter.push(delta < 0n ? -delta : delta);
      residual += delta;
    }
    first ??= h;
    last = { h, s };
    valid++;
  }
  return { epoch, total:samples.length, valid, ...counts,
    residualMs:valid < 2 ? null : ms(residual),
    ppm:valid < 2 ? null : Number(residual * 1000000n) / Number(last.h - first),
    jitter:distribution(jitter) };
}

function intervals(events, from, to, config, complete, sharedClock) {
  const values = [], missing = {};
  let negative = 0;
  for (const e of events) {
    if (e[from] != null && e[to] != null && (from !== 'raw' || sharedClock)) {
      const delta = ns(e[to]) - ns(e[from]);
      if (delta < 0n) negative++;
      else values.push(delta);
      continue;
    }
    let reason = 'pending';
    if (from === 'raw' && !sharedClock && e.raw != null && e.receive != null) reason = 'unknownClock';
    else if (!complete) reason = 'incomplete';
    else if (to === 'preview' && !config.previewEnabled) reason = 'disabled';
    else if (to === 'preview' && e.overflow) reason = 'overflow';
    else if (e.state === 'rejected' || e.state === 'cleared') reason = e.state;
    else if (to === 'result' && e.hit === false) reason = 'noHit';
    else if (to === 'result' && e.hit && !e.resultFailed) reason = 'noVisual';
    else if (e[to + 'Failed']) reason = 'frameFailed';
    missing[reason] = (missing[reason] ?? 0) + 1;
  }
  return { total:events.length, ...distribution(values), negative, missing };
}

export function analyze(records, { sharedClock=false, output='unknown' } = {}) {
  const header = records[0], summary = records.at(-1), c = header?.captureConfig;
  if (header?.kind !== 'header' || header.traceVersion !== 1 ||
      !['v0.1.3-timing','v0.1.4-mania','v0.2.0-arc','v0.3.0-gesture'].includes(c?.policy) || header.provenance?.policyVersion !== c.policy)
    throw Error('TraceUnsupportedVersion');
  const hand = c.policy === 'v0.3.0-gesture';
  if (hand ? c.arc !== undefined : c.gesture !== undefined) throw Error('TraceInvalidSchema: unexpected module');
  if (hand || c.policy === 'v0.2.0-arc') {
    const a = hand ? c.gesture : c.arc;
    if (c.mania !== undefined || !a || Object.keys(a).length !== 4 ||
        a.gameId !== (hand ? 4 : 3) || a.ruleVersion !== 1 || a.replayVersion !== 2 ||
        typeof a.chartHash !== 'string' || !/^[0-9]{1,20}$/.test(a.chartHash) ||
        BigInt(a.chartHash) > 18446744073709551615n)
      throw Error(hand ? 'TraceInvalidSchema: gesture' : 'TraceInvalidSchema: arc');
  } else if (c.arc !== undefined) throw Error('TraceInvalidSchema: unexpected arc');
  if (summary?.kind !== 'summary' || typeof summary.complete !== 'boolean')
    throw Error('TraceIncomplete');
  if (typeof c.previewEnabled !== 'boolean' || c.timeUnit !== 'ns' ||
      c.hostClock !== 'CLOCK_MONOTONIC' ||
      ![c.inputOffsetMs,c.visualOffsetMs].every(v => Number.isInteger(v) && Math.abs(v) <= 150))
    throw Error('TraceInvalidSchema: captureConfig');
  const downs = new Map(), segments = [];
  const pending = new Set();
  let pendingPeak = 0;
  let samples = [], epoch;
  const flush = () => {
    if (samples.length) segments.push(drift(epoch, samples));
    samples = [];
  };
  for (const r of records) {
    if (r.kind === 'clock' && r.caller === 'update' && r.query === 'clockSample') {
      if (epoch !== r.epoch) flush();
      epoch = r.epoch;
      samples.push(r);
    }
    if (r.kind === 'input') {
      if (r.stage === 'pending') pending.add(r.eventSequence);
      if (r.stage === 'terminal') pending.delete(r.eventSequence);
      pendingPeak = Math.max(pendingPeak,pending.size);
    }
    if (r.kind === 'input' && r.phase === 'DOWN') {
      const id = r.eventSequence;
      if (r.stage === 'receive') {
        if (downs.has(id)) throw Error('TraceInvalidValue: duplicate DOWN');
        downs.set(id, { raw:r.rawHostTime, receive:r.receiveHostTime });
      }
      const event = downs.get(id);
      if (!event) {
        if (summary.complete) throw Error('TraceMissingReference: DOWN');
        continue;
      }
      if (r.consumeHostTime != null) event.consume ??= r.consumeHostTime;
      if (r.stage === 'terminal') {
        if (event.state) throw Error('TraceInvalidValue: duplicate terminal');
        event.state = r.disposition;
        if (r.disposition === 'accepted') {
          if (typeof r.hit !== 'boolean' || r.acceptedHostTime == null)
            throw Error('TraceInvalidSchema: accepted DOWN');
          event.accept = r.acceptedHostTime;
          event.hit = r.hit;
        }
      }
    }
    if (r.kind === 'timing') {
      const event = downs.get(r.eventSequence);
      if (!event) {
        if (summary.complete) throw Error('TraceMissingReference: timing');
        continue;
      }
      if (['previewFailed','resultFailed','overflow'].includes(r.metric)) event[r.metric] = true;
      else if (['preview','result'].includes(r.metric) && event[r.metric] == null)
        event[r.metric] = r.submitHostTime;
      else throw Error('TraceInvalidValue: timing');
    }
  }
  flush();
  const events = [...downs.values()];
  const measure = (from,to) => intervals(events, from,to,c,summary.complete,sharedClock);
  return { runId:header.runId, output, pendingPeak, inputOffsetMs:c.inputOffsetMs,
    visualOffsetMs:c.visualOffsetMs, previewEnabled:c.previewEnabled,
    watermarkDelayMs:40+Math.max(0,c.inputOffsetMs),
    nominalWaitFromMappingMs:40+Math.max(0,-c.inputOffsetMs), actualRefreshHz:header.provenance.actualRefreshHz ?? 'unknown',
    complete:summary.complete, captureDropped:summary.captureDropped,
    failedFrames:summary.failedFrames, previewDropped:summary.previewDropped, segments,
    rawToReceive:measure('raw','receive'), receiveToConsume:measure('receive','consume'),
    consumeToAccept:measure('consume','accept'), receiveToPreview:measure('receive','preview'),
    acceptToResult:measure('accept','result'),
    previewBeforeAccept:events.filter(e => e.preview != null && e.accept != null &&
      e.receive != null && e.consume != null && ns(e.preview) >= ns(e.receive) &&
      ns(e.accept) >= ns(e.consume) && ns(e.preview) < ns(e.accept)).length };
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  try {
    const [file, ...args] = process.argv.slice(2);
    if (!file || args.some(x => x !== '--shared-clock' && !/^--output=.+/.test(x)))
      throw Error('usage: node tools/input-trace/timing.mjs FILE [--shared-clock] [--output=ROUTE]');
    const rows = readFileSync(file, 'utf8').trimEnd().split(/\r?\n/).map(line => JSON.parse(line));
    console.log(JSON.stringify(analyze(rows, { sharedClock:args.includes('--shared-clock'),
      output:args.find(x => x.startsWith('--output='))?.slice(9) }), null, 2));
  } catch (e) {
    console.error(e.message);
    process.exitCode = 1;
  }
}
