"""Drive a TASK-007 injected HAP. Verify phase coverage in the exported trace."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import re
import runpy
import time

m = runpy.run_path(str(Path(__file__).with_name('device-test.py')))
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--hdc', required=True)
parser.add_argument('--scenario', choices=['life','rate','cancel','gesture','switch'], default='life')
args = parser.parse_args()

def shell(*cmd):
    return m['run'](args.hdc, 'shell', *cmd)

def layout():
    nodes = m['snapshot'](args.hdc,'task007-'+args.scenario)
    text = [n.get('text','') for n in nodes if n.get('type')=='Text']
    print(text, flush=True)
    assert any(label in text for label in ('TASK-007 · injected', 'v0.1.2-runtime · injected',
                                           'v0.1.3-timing · injected'))
    return nodes

def button(label):
    m['click'](args.hdc,label)

def position():
    surface = next(n for n in layout() if n.get('type')=='XComponent')
    x,y,r,b = map(int,re.findall(r'\d+',surface['bounds']))
    return str((x+r)//2),str((y+b)//2)

def hold(point, duration):
    shell('uinput','-T','-d',*point,'-i',str(duration),'-u',*point)

def home():
    shell('uitest','uiInput','keyEvent','Home')
    time.sleep(1)
    shell('aa','start','-b',m['BUNDLE'],'-a','EntryAbility')
    time.sleep(1)

nodes = layout()
if any('已保存' in n.get('text','') for n in nodes):
    raise RuntimeError('Cold start required before each captured run')
point = position()
if args.scenario=='rate':
    button('120 Hz')
button('开始')
# Allow the real renderer to begin before injecting the gesture.
time.sleep(.9)
if args.scenario=='life':
    hold(point,80)
    button('暂停')
    layout()
    button('恢复')
    button('Seek 50%')
    home()
    layout()
    button('重建画面')
    time.sleep(.8)
    button('调整尺寸')
    point = position()
    button('恢复')
    time.sleep(.35)
    hold(point,100)
    time.sleep(5)
elif args.scenario=='cancel':
    with ThreadPoolExecutor(max_workers=1) as pool:
        touch = pool.submit(hold,point,1200)
        time.sleep(.4)
        home()
        touch.result()
    layout()
    button('恢复')
    time.sleep(9)
else:
    x,y = map(int,point)
    with ThreadPoolExecutor(max_workers=1) as pool:
        if args.scenario=='gesture':
            touch = pool.submit(shell,'uinput','-T','-m',str(x-450),str(y),str(x+450),str(y),'900')
        else:
            touch = pool.submit(shell,'uinput','-T','-m',str(x-300),str(y),str(x-80),str(y+80),
                                str(x+300),str(y),str(x+80),str(y+80),'2200' if args.scenario=='switch' else '1300')
        time.sleep(.98 if args.scenario=='switch' else .45)
        print([line for line in shell('hidumper','-s','RenderService','-a','screen').splitlines()
               if 'activeMode' in line],flush=True)
        touch.result()
    time.sleep(7.5)
assert any('已保存' in n.get('text','') for n in layout())
