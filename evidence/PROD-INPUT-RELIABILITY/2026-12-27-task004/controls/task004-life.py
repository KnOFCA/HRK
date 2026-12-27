import runpy,time,re,sys
m=runpy.run_path('tools/device-test.py')
h=sys.argv[1]
run=lambda *a:m['run'](h,'shell',*a)
def layout():
 nodes=m['snapshot'](h,'task004')
 print([n['text'] for n in nodes if n.get('type')=='Text'],flush=True)
 assert any('TASK-004 · injected' in n.get('text','') for n in nodes)
 return nodes
def click(label):
 m['click'](h,label)
def touch():
 n=next(n for n in layout() if n['type']=='XComponent')
 x,y,r,b=map(int,re.findall(r'\d+',n['bounds']))
 run('uinput','-T','-d',str((x+r)//2),str((y+b)//2),'-i','60','-u',str((x+r)//2),str((y+b)//2))
layout()
click('开始')
click('暂停')
layout()
click('恢复')
click('Seek 50%')
run('uitest','uiInput','keyEvent','Home')
time.sleep(.6)
run('aa','start','-b',m['BUNDLE'],'-a','EntryAbility')
time.sleep(1)
layout()
click('重建画面')
time.sleep(.6)
click('调整尺寸')
click('恢复')
touch()
time.sleep(5)
layout()
