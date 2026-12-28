"""Drive one S4 Play sample on a freshly launched HRK test or standard HAP."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import re
import runpy
import time

helpers = runpy.run_path(str(Path(__file__).with_name('device-test.py')))
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--hdc', required=True)
parser.add_argument('--output', required=True, type=Path)
parser.add_argument('--standard', action='store_true')
parser.add_argument('--preview', action='store_true')
parser.add_argument('--bias', choices=['zero','positive','negative'], default='zero')
parser.add_argument('--controls', action='store_true', help='check trial interruption, draft cancel and reset')
parser.add_argument('--configure-only', action='store_true')
args = parser.parse_args()
folder = args.output
folder.mkdir(parents=True, exist_ok=True)
run = helpers['run']
hd = args.hdc
bundle = helpers['BUNDLE']
label = '-'.join(('off' if args.standard else 'on', 'preview' if args.preview else 'plain', args.bias))

def shell(*cmd):
    return run(hd, 'shell', *cmd)

def snapshot():
    nodes = helpers['snapshot'](hd,'timing-'+label)
    texts = [n['text'] for n in nodes if n.get('text') and n['type'] in ('Text','Button')]
    print(json.dumps(texts,ensure_ascii=False),flush=True)
    assert ('v0.1.3 · ReferenceGame' if args.standard else 'v0.1.3-timing · injected') in texts
    return nodes

def click(text):
    helpers['click'](hd,text)
    time.sleep(.35)

def component(nodes, kind, index=0):
    found = [n for n in nodes if n['type']==kind]
    assert len(found)>index, (kind,[n.get('type') for n in nodes])
    return found[index]

def point(node, ratio=.5):
    x,y,r,b = map(int,re.findall(r'\d+',node['bounds']))
    return str(int(x+(r-x)*ratio)),str((y+b)//2)

def tap(node, ratio=.5):
    shell('uitest','uiInput','click',*point(node,ratio))
    time.sleep(.35)

def check_default(nodes):
    texts = [n.get('text') for n in nodes]
    assert '触摸偏移 0 ms · 晚按调正' in texts and '画面提前 0 ms' in texts
    assert component(nodes,'Toggle')['checked']=='false'

def configure():
    nodes = snapshot()
    if args.standard:
        click('校准')
        nodes = snapshot()
    check_default(nodes)
    if args.controls:
        click('节拍试校')
        time.sleep(1)
        assert any(n.get('text')=='中止' for n in snapshot())
        shell('uitest','uiInput','keyEvent','Home')
        time.sleep(1)
        shell('aa','start','-b',bundle,'-a','EntryAbility')
        time.sleep(1)
        assert any('试校中断' in n.get('text','') for n in snapshot())
        tap(component(nodes,'Slider'),.8)
        tap(component(nodes,'Slider',1),.3)
        tap(component(nodes,'Toggle'))
        changed = snapshot()
        assert component(changed,'Toggle')['checked']=='true'
        click('归零')
        check_default(snapshot())
        tap(component(nodes,'Slider'),.25)
        click('取消')
        time.sleep(.6)
        click('校准')
        nodes = snapshot()
        check_default(nodes)
    if args.bias!='zero':
        tap(component(nodes,'Slider'),.7 if args.bias=='positive' else .3)
        tap(component(nodes,'Slider',1),.55 if args.bias=='positive' else .45)
    if args.preview:
        tap(component(nodes,'Toggle'))
    nodes = snapshot()
    assert (component(nodes,'Toggle')['checked']=='true') == args.preview
    bias = next(int(re.search(r'-?\d+',n['text'])[0]) for n in nodes if n.get('text','').startswith('触摸偏移'))
    assert (bias>0)-(bias<0) == {'positive':1,'negative':-1,'zero':0}[args.bias]
    click('确认')
    time.sleep(.7)
    return snapshot()

def play(nodes):
    x,y = map(int,point(component(nodes,'XComponent')))
    click('开始')
    time.sleep(.65)
    with ThreadPoolExecutor(max_workers=1) as pool:
        move = pool.submit(shell,'uinput','-T','-m',str(x-300),str(y),str(x-80),str(y+80),
                           str(x+300),str(y),str(x+80),str(y+80),'1300')
        time.sleep(.45)
        print([line for line in shell('hidumper','-s','RenderService','-a','screen').splitlines()
               if 'activeMode' in line],flush=True)
        move.result()
    time.sleep(6.7)
    nodes = snapshot()
    assert any(n.get('text')=='8.000 s' for n in nodes)
    if args.standard:
        helpers['export'](hd,label)
        for key,suffix in [('.replay','.replay'),('-metrics.json','.metrics.json'),('-result.json','.json')]:
            (folder/(label+suffix)).write_bytes((helpers['OUT']/(label+key)).read_bytes())
    else:
        name = re.search(r'已保存 (injected-\d+)',str(nodes))[1]
        for ext in ['.json','.jsonl','.replay']:
            run(hd,'file','recv','-b',bundle,'/data/storage/el2/base/haps/entry/files/'+name+ext,str(folder/(name+ext)))
        print(name,flush=True)

if __name__ == '__main__':
    ui = configure()
    if not args.configure_only:
        play(ui)
