"""Build an isolated TASK-004 debug HAP using the local Harmony signing profile."""
import argparse
import hashlib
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
args = parser.parse_args()
ide = args.deveco.resolve()
base = root / 'build'
base.mkdir(exist_ok=True)
work = Path(tempfile.mkdtemp(prefix='capture-', dir=base))
print(work, flush=True)
for name in subprocess.check_output(['git', 'ls-files', '.'], cwd=app, text=True).splitlines():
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

revision = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=root, text=True).strip()
subprocess.run(['git', 'diff', '--quiet', 'HEAD', '--', 'src', 'CMakeLists.txt'], cwd=root, check=True)
origin = 'injected' if args.injected else 'human'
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
      sourceRevision: '{revision}', specRevision: 'sha256:{digest(root / "specs/product/input-reliability/spec.md")}',
      policyVersion: 'v0.1.0-observe', deviceModel: deviceInfo.productModel,
      osVersion: deviceInfo.osFullName, chartSha256: '{digest(raw / "simple_sequence.json")}',
      audioSha256: '{digest(raw / "short_test.wav")}'
    }};
    this.message = hrk.beginCapture(metadata);
    if (this.message !== 'Ok') {{ this.run = ''; return false; }}
    return true;
  }}
  aboutToAppear()""")
insert('this.info = JSON.parse(hrk.status()) as RuntimeStatus;', """
      this.info = JSON.parse(hrk.status()) as RuntimeStatus;
      if (this.info.state === 5 && this.run && this.ready) { this.save(); }""")
insert('    clearTimeout(this.baselineTimer);', """
    if (this.run || Number(mode) !== 0 || performance) { return; }
    clearTimeout(this.baselineTimer);""")
insert('      this.message = hrk.initialize', """      if (this.run || !this.capture()) { return; }
      this.message = hrk.initialize""")
insert('      this.saved = hrk.exportReplay();', """
      if (!this.run) { return; }
      if (!this.frozen) {
        this.message = hrk.endCapture();
        if (this.message !== 'Ok') { return; }
        this.frozen = true;
      }
      this.ready = false;
      this.saved = hrk.exportReplay();""")
insert("context.filesDir + '/session.replay'", "context.filesDir + '/' + this.run + '.replay'")
insert("context.filesDir + '/session-result.json'", "context.filesDir + '/' + this.run + '.json'")
source = source[:source.index('      const metrics =')] + """
      this.message = hrk.exportCapture(context.filesDir + '/' + this.run + '.jsonl');
      if (this.message !== 'Ok') { return; }
      this.message = '已保存 ' + this.run + ' · 点 Play 准备下一轮';
      this.run = '';
      this.frozen = false;
""" + source[source.index('    } catch (error) { this.message = \'保存失败'):]
insert('v0.1.0 · ReferenceGame', 'TASK-004 · ' + origin)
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
print(hap, digest(hap))
