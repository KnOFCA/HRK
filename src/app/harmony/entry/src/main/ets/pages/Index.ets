import hrk from 'libhrk_entry.so';
import { common } from '@kit.AbilityKit';
import { fileIo } from '@kit.CoreFileKit';
import { util } from '@kit.ArkTS';

interface TrialStatus {
  input: number; visual: number; preview: boolean; running: boolean; complete: boolean;
  interrupted: boolean; valid: number; duplicates: number; outside: number;
  mad: number; suggestion: number; usable: boolean;
}

interface RuntimeStatus {
  time: number; state: number; score: number; perfect: number; miss: number;
  fps: number; frames: number; inputs: number; rejected: number; overflow: number; error: string; faultCause: string; pauseFailed: boolean;
}

@Entry
@Component
struct Index {
  @State info: RuntimeStatus = { time: 0, state: 0, score: 0, perfect: 0, miss: 0,
    fps: 0, frames: 0, inputs: 0, rejected: 0, overflow: 0, error: 'Ok', faultCause: 'none', pauseFailed: false };
  @State message: string = '正在加载测试资源';
  @State ready: boolean = false;
  @State mania: boolean = false;
  @State gestureMode: boolean = false;
  @State hasGestureReplay: boolean = false;
  private gestureReplay: ArrayBuffer = new ArrayBuffer(0);
  @State arc: boolean = false;
  @State hasArcReplay: boolean = false;
  @State arcWidth: number = 0;
  private surfaceReady: boolean = false;
  private arcReplay: ArrayBuffer = new ArrayBuffer(0);
  @State feedback: boolean = true;
  @State modeName: string = '';
  @State detail: string = '';
  @State detailIndex: number = 0;
  @State hasManiaReplay: boolean = false;
  private maniaReplay: ArrayBuffer = new ArrayBuffer(0);
  private referenceReplay: ArrayBuffer = new ArrayBuffer(0);
  @State surfaceVisible: boolean = true;
  @State compactSurface: boolean = false;
  @State editing: boolean = false;
  @State inputMs: number = 0;
  @State visualMs: number = 0;
  @State preview: boolean = false;
  @State trialInfo: TrialStatus = { input: 0, visual: 0, preview: false, running: false, complete: false,
    interrupted: false, valid: 0, duplicates: 0, outside: 0, mad: 0, suggestion: 0, usable: false };
  private loadGeneration: number = 0;
  private timer: number = -1;
  private baselineTimer: number = -1;
  private saved: ArrayBuffer = new ArrayBuffer(0);
  private currentPerformance: boolean = false;
  private savedPerformance: boolean = false;

  aboutToAppear(): void {
    this.load(0);
    this.timer = setInterval(() => {
      if (this.editing) {
        this.trialInfo = JSON.parse(hrk.timingStatus()) as TrialStatus;
      } else {
        this.info = JSON.parse(hrk.status()) as RuntimeStatus;
        if ((this.gestureMode || this.arc || (this.mania && this.feedback)) && this.ready && this.info.state === 5 && !this.detail) {
          this.showDetail(0);
        }
      }
    }, 100);
  }
  aboutToDisappear(): void { this.loadGeneration++; clearTimeout(this.baselineTimer); clearInterval(this.timer); hrk.command('stop'); }

  showDetail(index: number): void {
    this.detailIndex = index;
    this.detail = hrk.feedbackPage(index);
  }

  switchModule(): void {
    const next = !this.mania && !this.arc && !this.gestureMode;
    const spatial = this.mania;
    const hand = this.arc;
    this.message = hrk.selectGame(next ? 'mania' : spatial ? 'arc' : hand ? 'gesture' : 'reference');
    if (this.message !== 'Ok') { return; }
    this.mania = next;
    this.arc = spatial;
    this.gestureMode = hand;
    this.saved = next ? this.maniaReplay : spatial ? this.arcReplay : hand ? this.gestureReplay : this.referenceReplay;
    this.load(0);
  }

  async load(mode: number, performance: boolean = false, restart: boolean = false): Promise<void> {
    if ((this.arc || this.gestureMode) && !this.surfaceReady) { return; }
    const generation = ++this.loadGeneration;
    clearTimeout(this.baselineTimer);
    if (this.mania && (performance || (mode === 1 && this.saved.byteLength === 0))) {
      this.message = '请先保存本模块的 Replay';
      return;
    }
    if ((this.arc || this.gestureMode) && mode === 1 && this.saved.byteLength === 0) { this.message = "请先保存本模块回放"; return; }
    if (!this.gestureMode && !this.arc && !this.mania && mode === 1 && this.saved.byteLength > 0) { performance = this.savedPerformance; }
    this.detail = '';
    this.modeName = '';
    if (restart) { this.act('stop'); }
    this.currentPerformance = performance;
    this.ready = false;
    try {
      const context = this.getUIContext().getHostContext() as common.UIAbilityContext;
      const chart = await context.resourceManager.getRawFileContent(this.gestureMode ? 'gesture_mixed.json' : this.arc ? 'arc_motion.json' : this.mania ? 'mania_mixed.json' : performance ? 'performance.json' : 'simple_sequence.json');
      const audio = await context.resourceManager.getRawFileContent((this.mania || this.arc || this.gestureMode) ? 'mania_clicks.wav' : performance ? 'performance.wav' : 'short_test.wav');
      let replay = this.saved;
      if (mode === 1 && replay.byteLength === 0) {
        replay = (await context.resourceManager.getRawFileContent('mixed.replay')).buffer as ArrayBuffer;
      }
      if (generation !== this.loadGeneration || this.editing) { return; }
      this.message = hrk.initialize(util.TextDecoder.create('utf-8').decodeToString(chart),
        audio.buffer as ArrayBuffer, mode, replay, this.gestureMode || this.arc || this.feedback);
      this.ready = this.message === 'Ok';
      if (this.ready) {
        this.modeName = mode === 0 ? '真人 Play' : mode === 1 ? '回放 Replay' : '演示 AutoPlay';
        if (restart) { this.act('start'); }
        const loaded = JSON.parse(hrk.status()) as RuntimeStatus;
        this.info = loaded;
      }
      if (performance && this.ready) {
        this.ready = false;
        this.message = '资源已准备，3 秒后开始基线';
        this.baselineTimer = setTimeout(() => {
          this.ready = true; this.act('start'); this.act('measure');
        }, 3000);
      }
    } catch (error) { this.message = '资源加载失败：' + String(error); }
  }
  act(name: string, value: number = 0): void { if (name === 'stop') { clearTimeout(this.baselineTimer); } this.message = hrk.command(name, value); }
  save(): void {
    try {
      const snapshot = hrk.exportSnapshot();
      this.saved = snapshot.replay;
      if (this.gestureMode) {
        this.gestureReplay = this.saved;
        this.hasGestureReplay = true;
      } else if (this.arc) {
        this.arcReplay = this.saved;
        this.hasArcReplay = true;
      } else if (this.mania) {
        this.maniaReplay = this.saved;
        this.hasManiaReplay = true;
      } else {
        this.referenceReplay = this.saved;
        this.savedPerformance = this.currentPerformance;
      }
      const context = this.getUIContext().getHostContext() as common.UIAbilityContext;
      const path = context.filesDir + '/session.replay';
      const file = fileIo.openSync(path, fileIo.OpenMode.CREATE | fileIo.OpenMode.READ_WRITE | fileIo.OpenMode.TRUNC);
      try { fileIo.writeSync(file.fd, this.saved); } finally { fileIo.closeSync(file); }
      const result = fileIo.openSync(context.filesDir + '/session-result.json', fileIo.OpenMode.CREATE | fileIo.OpenMode.READ_WRITE | fileIo.OpenMode.TRUNC);
      try { fileIo.writeSync(result.fd, snapshot.result); } finally { fileIo.closeSync(result); }
      const metrics = fileIo.openSync(context.filesDir + '/frame-metrics.json', fileIo.OpenMode.CREATE | fileIo.OpenMode.READ_WRITE | fileIo.OpenMode.TRUNC);
      try { fileIo.writeSync(metrics.fd, hrk.exportMetrics()); } finally { fileIo.closeSync(metrics); }
      this.message = 'Replay 已保存：' + path;
    } catch (error) { this.message = '保存失败：' + String(error); }
  }
  openTiming(): void {
    const current = JSON.parse(hrk.status()) as RuntimeStatus;
    if (current.state === 3 || current.state === 4 || current.faultCause !== 'none') { return; }
    this.loadGeneration++;
    clearTimeout(this.baselineTimer);
    if (current.state === 2) { this.act('stop'); }
    this.ready = false;
    hrk.trial();
    this.trialInfo = JSON.parse(hrk.timingStatus()) as TrialStatus;
    this.inputMs = this.trialInfo.input;
    this.visualMs = this.trialInfo.visual;
    this.preview = this.trialInfo.preview;
    this.editing = true;
    this.message = 'Ok';
  }

  closeTiming(confirm: boolean): void {
    hrk.trial();
    if (confirm) {
      this.message = hrk.setTiming(this.inputMs, this.visualMs, this.preview);
      if (this.message !== 'Ok') { return; }
    }
    this.editing = false;
    this.load(0);
  }

  @Builder
  settingsPanel() {
    Column({ space: 6 }) {
      Text('先听 4 拍，再跟随声音点按上方区域 16 次').fontColor('#e8f7f3')
      Text('触摸偏移 ' + this.inputMs + ' ms · 晚按调正').fontColor('#9ae4d0')
      Slider({ value: this.inputMs, min: -150, max: 150, step: 1 })
        .onChange((v: number) => { this.inputMs = Math.round(v); })
      Text('画面提前 ' + this.visualMs + ' ms').fontColor('#9ae4d0')
      Slider({ value: this.visualMs, min: -150, max: 150, step: 1 }).enabled(!this.trialInfo.running)
        .onChange((v: number) => { this.visualMs = Math.round(v); })
      Row({ space: 12 }) {
        Text('触摸提示 · 不代表命中').fontColor('#e8f7f3')
        Toggle({ type: ToggleType.Switch, isOn: this.preview }).onChange((on: boolean) => { this.preview = on; })
      }
      Row({ space: 8 }) {
        Button(this.trialInfo.running ? '中止' : '节拍试校').onClick(() => {
          this.message = this.trialInfo.running ? hrk.trial() : hrk.trial(this.visualMs);
          this.trialInfo = JSON.parse(hrk.timingStatus()) as TrialStatus;
        })
        Button('采纳 ' + (this.trialInfo.usable ? this.trialInfo.suggestion + ' ms' : '建议'))
          .enabled(this.trialInfo.usable).onClick(() => { this.inputMs = this.trialInfo.suggestion; })
      }
      Text('有效 ' + this.trialInfo.valid + '  重复 ' + this.trialInfo.duplicates + '  窗外 ' + this.trialInfo.outside +
        (this.trialInfo.complete ? '  漏拍 ' + (16 - this.trialInfo.valid) + '  MAD ' + this.trialInfo.mad.toFixed(1) + ' ms' : ''))
        .fontColor('#e8f7f3').fontSize(13)
      Text(this.message !== 'Ok' ? this.message : this.trialInfo.interrupted ? '试校中断，请重试' :
        this.trialInfo.complete && !this.trialInfo.usable ? '样本不足或建议越界，请重试' :
        '建议包含个人反应偏差。曲首尾可能无法补偿，更换音频输出后请重试。')
        .fontColor('#f3c888').fontSize(12)
      Row({ space: 8 }) {
        Button('取消').onClick(() => { this.closeTiming(false); })
        Button('归零').enabled(!this.trialInfo.running).onClick(() => {
          this.inputMs = 0; this.visualMs = 0; this.preview = false;
        })
        Button('确认').enabled(!this.trialInfo.running).onClick(() => { this.closeTiming(true); })
      }
    }.width('100%')
  }

  build() {
    Column({ space: this.arc || this.gestureMode ? 4 : 10 }) {
      Row({ space: 12 }) {
        Text(this.editing ? '节拍校准' : 'Harmony Rhythm Kernel').fontSize(20).fontColor('#e8f7f3')
        if (!this.editing) {
          Button('校准').fontSize(14).height(32)
            .enabled(this.info.state !== 3 && this.info.state !== 4 && this.info.faultCause === 'none')
            .onClick(() => { this.openTiming(); })
        }
      }
      Row({ space: 10 }) {
        Text(this.gestureMode ? 'v0.3.0 · Gesture' : this.arc ? 'v0.2.0 · Arc' : this.mania ? 'v0.1.4fix · Mania · 4 轨' : 'v0.1.3 · ReferenceGame').fontSize(13).fontColor('#80aaa0')
        if (!this.editing) {
          Button(this.info.state === 2 || this.info.state === 3 || this.info.state === 4 ?
            '停止后切换' : this.mania ? '切换至 Arc' : this.arc ? '切换至 Gesture' : this.gestureMode ? '切换至 Reference' : '切换至 Mania').fontSize(13).height(30)
            .enabled((this.info.state === 0 || this.info.state === 5) && this.info.faultCause === 'none')
            .onClick(() => { this.switchModule(); })
        }
      }
      if ((this.gestureMode || this.arc) && !this.editing) {
        Text(this.modeName + (this.gestureMode ? ' · 跟随滑条 → 顺箭甩动 → 滑过空心环' : ' · 先单指，再双指交叉')).fontSize(14).fontColor('#9ae4d0')
        if (this.detail) {
          Text(this.detail).fontColor('#fff0bf').fontSize(14)
          Row({ space: 10 }) {
            Button('上一项').enabled(this.detailIndex > 0).onClick(() => { this.showDetail(this.detailIndex - 1); })
            Button('下一项').enabled(this.detailIndex + 1 < this.info.perfect + this.info.miss).onClick(() => { this.showDetail(this.detailIndex + 1); })
          }
        } else {
          Text(this.gestureMode ? '外圈收拢时按下，跟随十字，到终点松开。换手先按新指再松旧指。' : '外框收至白色判定线时按下，跟随十字移动，交叉不换手。到金线松开。')
            .fontSize(13).fontColor('#e8f7f3')
        }
      }
      if (this.mania && !this.editing) {
        Row({ space: 8 }) {
          Text(this.modeName).fontColor('#9ae4d0').fontSize(14)
          Button(this.feedback ? '判定反馈 · 开' : '判定反馈 · 关').fontSize(13).height(30)
            .enabled(this.ready && (this.info.state === 2 || this.info.state === 5))
            .onClick(() => {
              const current = JSON.parse(hrk.status()) as RuntimeStatus;
              if (current.state !== 2 && current.state !== 5) { return; }
              this.feedback = !this.feedback;
              this.load(0);
            })
        }
        if (this.detail) {
          Text(this.detail).fontSize(13).fontColor('#e8f7f3').width('100%')
          Row({ space: 8 }) {
            Button('上一项').enabled(this.detailIndex > 0).onClick(() => { this.showDetail(this.detailIndex - 1); })
            Button('下一项').enabled(this.detailIndex + 1 < this.info.perfect + this.info.miss)
              .onClick(() => { this.showDetail(this.detailIndex + 1); })
            Button('再练一次').onClick(() => { this.load(0, false, true); })
          }
        } else {
          Text('从左到右 1–4 轨 · 青色到白线点按，紫色按住，金色尾端到线松手')
            .fontSize(12).fontColor('#9ae4d0')
          Text('120 BPM · 预备 2 拍 → 按住第 1、3 轨 → 点第 2 轨 → 同放 → 点第 4 轨 → 空 2 拍')
          .fontSize(12).fontColor('#e8f7f3')
      }
      }
      if (!this.mania || this.ready) {
      Row({ space: 20 }) {
        Text(this.info.time.toFixed(3) + ' s').fontColor('#d7f5e9').fontSize(14)
        Text('PERFECT ' + this.info.perfect).fontColor('#d7f5e9').fontSize(14)
        Text('MISS ' + this.info.miss).fontColor('#d7f5e9').fontSize(14)
        Text('Score ' + this.info.score).fontColor('#d7f5e9').fontSize(14)
      }
      }
      Column() {
        if (this.surfaceVisible) {
          XComponent({ id: 'hrk-surface', type: XComponentType.SURFACE, libraryname: 'hrk_entry' })
            .width((this.arc || this.gestureMode) && this.arcWidth > 0 ? this.arcWidth * (this.compactSurface ? 0.8 : 1) :
              this.compactSurface ? '80%' : '100%').height('100%')
            .onLoad(() => {
              this.surfaceReady = true;
              if ((this.arc || this.gestureMode) && !this.ready && this.info.state === 0) { this.load(0); }
            })
            .onDestroy(() => { this.surfaceReady = false; })
        }
      }.width('100%').layoutWeight(1)
        .onAreaChange((_old: Area, area: Area) => {
          this.arcWidth = Math.floor(Math.min(Number(area.width), Number(area.height) * 1.6));
        })
      if (this.editing) {
        this.settingsPanel()
      } else {
      if (this.mania && this.ready && this.info.state === 5 && !this.feedback) {
        Button('再练一次').onClick(() => { this.load(0, false, true); })
      }
      Text('FPS ' + this.info.fps.toFixed(0) + ' · 输入 ' + this.info.inputs +
        ' · 迟到 ' + this.info.rejected + ' · 溢出 ' + this.info.overflow).fontColor('#80aaa0').fontSize(12)
      Row({ space: 8 }) {
        Button('Play').onClick(() => { this.load(0); })
        Button('Replay').enabled(this.gestureMode ? this.hasGestureReplay : this.arc ? this.hasArcReplay : !this.mania || this.hasManiaReplay).onClick(() => { this.load(1); })
        Button('AutoPlay').onClick(() => { this.load(2); })
        Button('开始').enabled(this.ready).onClick(() => { this.act('start'); })
      }
      Row({ space: 8 }) {
        Button('暂停').onClick(() => { this.act('pause'); })
        Button('恢复').onClick(() => { this.act('resume'); })
        Button('Seek 50%').onClick(() => { this.act('seek', 4); })
      }
      Row({ space: 8 }) {
        Button('停止').onClick(() => { this.act('stop'); })
        Button('保存 Replay').enabled(this.ready).onClick(() => { this.save(); })
        Button('120 Hz').onClick(() => { this.act('120hz'); })
        Button('60s 基线').enabled(!this.gestureMode && !this.arc && !this.mania).onClick(() => { this.load(2, true); })
      }
      Row({ space: 8 }) {
        Button('重建画面').onClick(() => {
          this.surfaceVisible = false;
          setTimeout(() => { this.surfaceVisible = true; }, 300);
        })
        Button('调整尺寸').onClick(() => { this.compactSurface = !this.compactSurface; })
      }
      Text(this.message === 'Ok' ? (this.info.state === 3 ? '播放中' : this.info.state === 4 ? '已暂停' : this.info.state === 5 ? '已结束' : '就绪') + (this.gestureMode ? ' · 实心标记跟随持有指，交叉不换手' : this.arc ? ' · 实框与分段框区分两指，顶部 ＋ 命中，－ 失误' : this.mania ? ' · 青色点按，紫色按住，金色尾端到线时松开' : ' · 音符到达横线时点击对应位置') : this.message)
        .fontSize(12).fontColor('#a9c7c0').maxLines(3)
      Text(this.info.faultCause === 'none' ? 'Native: ' + this.info.error :
        '播放异常 ' + this.info.faultCause + (this.info.pauseFailed ? ' · 暂停失败' : '') + ' · 请重新加载').fontSize(11).fontColor('#80aaa0')
      }
    }.padding(16).width('100%').height('100%').backgroundColor('#0a1525')
  }
}
