from pathlib import Path
import sys
root=Path.cwd()
d=root/'build/gesture-s4'
base=(root/'tools/harmony/build-input-capture.py').read_text(encoding='utf8')
# Reuse the isolated staging and signing steps. Replace only the test page and entry point.
base=base.replace('Path(__file__).resolve().parents[2]','Path.cwd()')
base=base[:base.index('source = page.read_text')]+'''
import shutil
for name in ('transfer.replay','transfer.json'):
    shutil.copyfile(d/name,raw/name)
source = """import hrk from 'libhrk_entry.so';
import { common } from '@kit.AbilityKit';
import { fileIo } from '@kit.CoreFileKit';
@Entry
@Component
struct Matrix {
  @State report: string = 'Testing Gesture';
  aboutToAppear(): void {
    const context = this.getUIContext().getHostContext() as common.UIAbilityContext;
    const dir = context.cacheDir + '/hrk-s4-';
    const assets: string[] = ['gesture_mixed.json','mania_clicks.wav','transfer.replay','transfer.json'];
    try {
      for (let name of assets) {
        const data = context.resourceManager.getRawFileContentSync(name);
        const f = fileIo.openSync(dir + name, fileIo.OpenMode.CREATE | fileIo.OpenMode.WRITE_ONLY | fileIo.OpenMode.TRUNC);
        try { fileIo.writeSync(f.fd,data.buffer as ArrayBuffer); } finally { fileIo.closeSync(f); }
      }
      this.report = hrk.selectGame(dir);
    } finally {
      for (let name of assets) { fileIo.unlinkSync(dir + name); }
    }
  }
  build() { Column() { Text(this.report).fontSize(18) } }
}
"""
native=main/'cpp/gesture_probe.cpp'
code=(root/'src/platform/harmony/entry.cpp').read_text(encoding='utf8')
matrix=(root/'tests/replay_matrix.cpp').read_text().replace('../tools/',root.as_posix()+'/tools/').replace('int main(int argc, char **argv)', 'int checkReplay(int argc, const char **argv)').replace('} catch (const std::exception', 'return 0; } catch (const std::exception')
code=matrix+code
a=code.index('  const auto name=readString(env,args[0],32);')
b=code.index(' }catch',a)
code=code[:a]+"""  const auto dir=readString(env,args[0],256);
  const auto chart=dir+"gesture_mixed.json", wav=dir+"mania_clicks.wav", replay=dir+"transfer.replay", expected=dir+"transfer.json";
  const char* files[]={"matrix",chart.c_str(),wav.c_str(),replay.c_str(),expected.c_str(),"gesture"};
  hrk::gesture::GestureGame game;
  for(auto bad:{"{}",R"({"format":"hrk-gesture-1","notes":[]})",R"({"format":"hrk-gesture-1","notes":[{"type":"flick","direction":"left","x":1,"y":1,"tMs":1}]})"}){
    try{game.createChartLoader()->load(bad);return string(env,"invalid chart accepted");}
    catch(const hrk::Failure& f){if(f.error!=hrk::Error::ChartParseError)return string(env,"wrong error");}
  }
  return string(env,checkReplay(6,files)==0?"PASS Gesture 30/60/90/120 x 100 and 3 invalid charts":"FAIL Gesture matrix");
"""+code[b:]
native.write_text(code,encoding='utf8')
with cmake.open('a') as f:
    print('set_property(TARGET hrk_entry PROPERTY SOURCES "' + native.as_posix() + '")',file=f)
    print('target_link_libraries(hrk_entry PRIVATE hrk_platform_headless)',file=f)
''' + base[base.index('page.write_text(source'):]
exec(compile(base,'isolated-matrix','exec'))
