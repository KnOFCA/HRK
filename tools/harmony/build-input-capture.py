"""Build an isolated TASK-007 debug HAP using the local Harmony signing profile."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
app = root / 'src/app/harmony'
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--deveco', type=Path, required=True)
parser.add_argument('--injected', action='store_true', help='label automated runs separately')
parser.add_argument('--hold-controls', action='store_true', help='pause and seek during injected holds')
parser.add_argument('--no-feedback', action='store_true', help='disable judgment display in the isolated comparison build')
parser.add_argument('--gesture', action='store_true', help='capture mixed gestures')
parser.add_argument('--arc', action='store_true', help='capture the spatial exercise')
parser.add_argument('--mania', action='store_true', help='capture the four-track exercise')
parser.add_argument('--timing', action='store_true', help='capture v0.1.3 timing observations with confirmed settings')
parser.add_argument('--switch-during-touch', action='store_true', help='schedule a rate command during injected Play')
parser.add_argument('--baseline', choices=['on','off'], help='AutoPlay with trace enabled or disabled')
parser.add_argument('--hz', type=int, choices=[30,60,90,120], default=60)
parser.add_argument('--cancel-gesture', action='store_true', help='use a competing parent pan gesture for injected cancellation')
args = parser.parse_args()
if sum((args.arc, args.mania, args.gesture)) > 1:
    parser.error('select one module')
if args.switch_during_touch and (not args.injected or args.baseline):
    parser.error('--switch-during-touch requires --injected Play')
if args.hz not in (60,120) and not args.baseline:
    parser.error('30/90 Hz probes are baseline-only')
if args.cancel_gesture and (not args.injected or args.baseline):
    parser.error('--cancel-gesture requires --injected Play')
if args.hold_controls and (not args.mania or not args.injected or args.baseline or args.switch_during_touch):
    parser.error('--hold-controls requires injected Mania Play without a rate switch')
ide = args.deveco.resolve()
base = root / 'build'
base.mkdir(exist_ok=True)
work = Path(tempfile.mkdtemp(prefix='capture-', dir=base))
print(work, flush=True)
names = set(subprocess.check_output(['git', 'ls-files', '.'], cwd=app, text=True).splitlines())
names.update('entry/src/main/resources/rawfile/' + item for item in ('mania_clicks.wav', 'mania_mixed.json', 'arc_motion.json', 'gesture_mixed.json'))
for name in sorted(names):
    (work / name).parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(app / name, work / name)

main = work / 'entry/src/main'
cmake = main / 'cpp/CMakeLists.txt'
cmake.write_text(cmake.read_text().replace('${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../..',
                                          root.as_posix()))
page = main / 'ets/pages/Index.ets'
raw = main / 'resources/rawfile'
def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def source_revision():
    files = subprocess.check_output(['git','ls-files','--cached','--others','--exclude-standard','--','src','CMakeLists.txt', 'tools/harmony/build-input-capture.py'], cwd=root, text=True).splitlines()
    checksum = hashlib.sha256()
    for name in sorted(files):
        checksum.update(name.encode() + b'\0' + (root/name).read_bytes())
    return 'sha256:' + checksum.hexdigest()

revision = source_revision()
policy = 'v0.1.3-timing' if args.timing else 'v0.1.2-runtime'
spec_file = 'timing-calibration' if args.timing else 'runtime-reliability'
if args.gesture:
    policy = 'v0.3.0-gesture'
    spec_file = 'gesture-reference'
if args.arc:
    policy = 'v0.2.0-arc'
    spec_file = 'arc-reference'
if args.mania:
    policy = 'v0.1.4-mania'
    spec_file = 'mania-reference'
origin = 'synthetic' if args.baseline else ('injected' if args.injected else 'human')
source = page.read_text(encoding='utf-8')
def insert(marker, replacement):
    global source
    if source.count(marker) != 1:
        raise RuntimeError(marker)
    source = source.replace(marker, replacement)

insert("import hrk from", """import { deviceInfo } from '@kit.BasicServicesKit';
import { InputCaptureMetadata } from 'libhrk_entry.so';
import hrk from""")
insert('  aboutToAppear()', f"""  private run: string = '';
  private frozen: boolean = false;
  private capture(): boolean {{
    this.run = '{origin}-' + Date.now().toString();
    const metadata: InputCaptureMetadata = {{
      runId: this.run, origin: '{origin}', buildMode: 'Debug', actualRefreshHz: null,
      sourceRevision: '{revision}', specRevision: 'sha256:{digest(root / "specs/product" / spec_file / "spec.md")}',
      policyVersion: '{policy}', deviceModel: deviceInfo.productModel,
      osVersion: deviceInfo.osFullName, chartSha256: '{digest(raw / "simple_sequence.json")}',
      audioSha256: '{digest(raw / "short_test.wav")}'
    }};
    this.message = hrk.beginCapture(metadata);
    if (this.message !== 'Ok') {{ this.run = ''; return false; }}
    return true;
  }}
  aboutToAppear()""")
insert('        this.info = JSON.parse(hrk.status()) as RuntimeStatus;', """
      this.info = JSON.parse(hrk.status()) as RuntimeStatus;
      if (this.info.state === 5 && this.run && this.ready) { this.save(); }""")
insert('    const generation = ++this.loadGeneration;', """
    if (this.run || Number(mode) !== 0 || performance) { return; }
    const generation = ++this.loadGeneration;""")
insert('      this.message = hrk.initialize', """      if (this.run || !this.capture()) { return; }
      this.message = hrk.initialize""")
insert('      const snapshot = hrk.exportSnapshot();', """
      if (!this.run) { return; }
      if (!this.frozen) {
        this.message = hrk.endCapture();
        if (this.message !== 'Ok') { return; }
        this.frozen = true;
      }
      this.ready = false;
      const snapshot = hrk.exportSnapshot();""")
insert("context.filesDir + '/session.replay'", "context.filesDir + '/' + this.run + '.replay'")
insert("context.filesDir + '/session-result.json'", "context.filesDir + '/' + this.run + '.json'")
source = source[:source.index('      const metrics =')] + """
      this.message = hrk.exportCapture(context.filesDir + '/' + this.run + '.jsonl');
      if (this.message !== 'Ok') { return; }
      this.message = '已保存 ' + this.run + ' · 请冷启动下一轮';
      this.run = '';
      this.frozen = false;
""" + source[source.index('    } catch (error) { this.message = \'保存失败'):]
insert('v0.1.3 · ReferenceGame', policy + ' · ' + origin)
if args.timing and not args.baseline:
    # Configure before capture so the trial never appears in the formal trace.
    insert('this.load(0);\n    this.timer', 'this.openTiming();\n    this.timer')
if args.gesture:
    insert(digest(raw/'simple_sequence.json'), digest(raw/'gesture_mixed.json'))
    insert(digest(raw/'short_test.wav'), digest(raw/'mania_clicks.wav'))
    insert('  aboutToAppear(): void {', """  aboutToAppear(): void {
    this.message = hrk.selectGame('gesture');
    if (this.message !== 'Ok') { return; }
    this.gestureMode = true;""")
if args.arc:
    insert(digest(raw/'simple_sequence.json'),digest(raw/'arc_motion.json'))
    insert(digest(raw/'short_test.wav'),digest(raw/'mania_clicks.wav'))
    insert('  aboutToAppear(): void {', """  aboutToAppear(): void {
    this.message = hrk.selectGame('arc');
    if (this.message !== 'Ok') { return; }
    this.arc = true;""")
if args.mania:
    insert(digest(raw/'simple_sequence.json'),digest(raw/'mania_mixed.json'))
    insert(digest(raw/'short_test.wav'),digest(raw/'mania_clicks.wav'))
    insert('  aboutToAppear(): void {', """  aboutToAppear(): void {
    this.message = hrk.selectGame('mania');
    if (this.message !== 'Ok') { return; }
    this.mania = true;""")
if args.no_feedback:
    insert('@State feedback: boolean = true;', '@State feedback: boolean = false;')
if args.hold_controls:
    # Another OS touch injector cancels the gesture before the command arrives.
    # Use the existing ArkTS control path with the original pointers still down.
    insert("this.act('start'); })", """this.act('start');
          if (this.message === 'Ok') {
            this.baselineTimer = setTimeout(() => {
              this.act('pause');
              this.act('seek', 1.15);
              this.act('resume');
            }, 1400);
          }
        })""")
if args.switch_during_touch:
    # A second system pointer injector cancels the active gesture. Schedule
    # the same ArkTS command from the test page instead.
    insert("this.act('start'); })", """this.act('start');
          if (this.message === 'Ok') {
            this.baselineTimer = setTimeout(() => { this.act('120hz'); }, 1300);
          }
        })""")
if args.baseline:
    insert('this.load(0);\n    this.timer', 'this.load(2, true);\n    this.timer')
    insert('Number(mode) !== 0 || performance', 'Number(mode) !== 2 || !performance')
    if args.gesture:
        insert("this.info.state === 0) { this.load(0); }",
               "this.info.state === 0) { this.load(2, true); }")
        sample = raw / 'gesture_mixed.json'
        notes = json.loads(sample.read_bytes())['notes']
        repeated = []
        for offset in range(0, 60000, 5000):
            for original in notes:
                note = json.loads(json.dumps(original))
                for point in note.get('points', [note]):
                    point['tMs'] += offset
                repeated.append(note)
        chart = raw / 'gesture_performance.json'
        chart.write_text(json.dumps(dict(format='hrk-gesture-1', notes=repeated)), encoding='utf-8')
        insert("'gesture_mixed.json'", "'gesture_performance.json'")
        insert("'mania_clicks.wav'", "'performance.wav'")
        insert(digest(sample), digest(chart))
        insert(digest(raw/'mania_clicks.wav'),digest(raw/'performance.wav'))
    elif args.arc:
        insert("this.info.state === 0) { this.load(0); }",
               "this.info.state === 0) { this.load(2, true); }")
        paths = []
        for t in range(500, 61000, 3200):
            for direction in (-1, 1):
                paths.append(dict(points=[dict(tMs=t+i*50, x=5000+direction*(3000-100*i),
                                              y=3000+100*abs(30-i)) for i in range(61)]))
        chart = raw / 'arc_performance.json'
        chart.write_text(json.dumps(dict(format='hrk-arc-1', arcs=paths),
                                    separators=(',', ':')), encoding='utf-8')
        insert("'arc_motion.json'", "'arc_performance.json'")
        insert("'mania_clicks.wav'", "'performance.wav'")
        insert(digest(raw/'arc_motion.json'),digest(chart))
        insert(digest(raw/'mania_clicks.wav'),digest(raw/'performance.wav'))
    elif args.mania:
        # Only the isolated test package uses the eight-track 64 s chart.
        notes = []
        for t in range(500, 63500, 500):
            for lane in range(8):
                hold = (lane + t // 500) % 2 == 0
                note = dict(type='hold' if hold else 'tap', lane=lane, startMs=t)
                if hold:
                    note['endMs'] = t + 300
                notes.append(note)
        chart = raw / 'mania_performance.json'
        chart.write_text(json.dumps(dict(format='hrk-mania-1', lanes=8, notes=notes),
                                    separators=(',', ':')), encoding='utf-8')
        insert("this.mania && (performance ||", "this.mania && (")
        insert("'mania_mixed.json'", "'mania_performance.json'")
        insert("'mania_clicks.wav'", "'performance.wav'")
        insert("v0.1.4fix · Mania · 4 轨", "Mania · 8 轨 · AutoPlay")
        insert("120 BPM · 预备 2 拍 → 按住第 1、3 轨 → 点第 2 轨 → 同放 → 点第 4 轨 → 空 2 拍",
               "性能采样 · 八轨和弦与长按 · 1008 个对象")
        insert(digest(raw/'mania_mixed.json'),digest(chart))
        insert(digest(raw/'mania_clicks.wav'),digest(raw/'performance.wav'))
    else:
        insert(digest(raw/'simple_sequence.json'),digest(raw/'performance.json'))
        insert(digest(raw/'short_test.wav'),digest(raw/'performance.wav'))
    insert("this.run = 'synthetic-'", f"this.run = 'baseline-{args.baseline}-{args.hz}-'")
    if args.hz in (30,90):
        # Override only the isolated probe's requested rate. Keep the production
        # command, timing and component lifetime unchanged in the repository.
        entry = root / 'src/platform/harmony/entry.cpp'
        probe = main / 'cpp/rate_probe.cpp'
        original = entry.read_text(encoding='utf-8')
        marker = 'range{120,120,120}'
        if original.count(marker) != 1:
            raise RuntimeError('Unexpected rate request')
        probe.write_text(original.replace(marker, 'range{' + ','.join([str(args.hz)]*3) + '}'), encoding='utf-8')
        with cmake.open('a', encoding='utf-8') as config:
            config.write(f'\nset_property(TARGET hrk_entry PROPERTY SOURCES "{probe.as_posix()}")\n')
    if args.hz != 60:
        insert("this.ready = true; this.act('start');", "this.ready = true; this.act('120hz'); this.act('start');")
    insert('      this.message = hrk.exportCapture', """      const metrics = fileIo.openSync(context.filesDir + '/' + this.run + '.metrics.json', fileIo.OpenMode.CREATE | fileIo.OpenMode.READ_WRITE | fileIo.OpenMode.TRUNC);
      try { fileIo.writeSync(metrics.fd, hrk.exportMetrics()); } finally { fileIo.closeSync(metrics); }
      this.message = hrk.exportCapture""")
    if args.baseline=='off':
        insert('this.message = hrk.beginCapture(metadata);', 'this.message = metadata.runId.length > 0 ? "Ok" : "Invalid";')
        insert('this.message = hrk.endCapture();', "this.message = 'Ok';")
        insert("this.message = hrk.exportCapture(context.filesDir + '/' + this.run + '.jsonl');", "this.message = 'Ok';")
if args.cancel_gesture:
    # ArkUI arbitrates the gesture. Only an actual XComponent CANCEL counts.
    insert(".layoutWeight(1)", """.layoutWeight(1)
      .priorityGesture(PanGesture({ direction: PanDirection.Horizontal, distance: 40 })
        .onActionStart(() => { this.message = 'Parent pan'; }))""")
page.write_text(source, encoding='utf-8')
env = dict(os.environ, JAVA_HOME=str(ide / 'jbr'), DEVECO_SDK_HOME=str(ide / 'sdk'),
           PATH=str(ide / 'tools/node') + os.pathsep + os.environ['PATH'])
profile = work / 'build-profile.json5'
try:
    shutil.copyfile(app / profile.name, profile)
    subprocess.run([ide / 'tools/ohpm/bin/ohpm.bat', 'install'], cwd=work, env=env, check=True)
    subprocess.run([ide / 'tools/node/node.exe', ide / 'tools/hvigor/bin/hvigorw.js',
                    '--mode', 'module', '-p', 'product=default', '-p', 'module=entry@default',
                    '-p', 'buildMode=debug', 'assembleHap', '--no-daemon'], cwd=work, env=env, check=True)
finally:
    profile.unlink(missing_ok=True)
hap = work / 'entry/build/default/outputs/default/entry-default-signed.hap'
if revision != source_revision():
    raise RuntimeError("Build inputs changed")
print(hap, digest(hap), revision)
