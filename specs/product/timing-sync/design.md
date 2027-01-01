# 计时设计评审

[契约和验收](spec.md) · 基线 ccdfae0。git diff 4341776 HEAD -- src/kernel src/interface 为空。dev 另有参考玩法、应用、平台和主机测试。

- session.cpp 的 advance 在 updateBuffered 前取样。复用 PlaybackProgress 的一次读取，未注入时用 monotonicNow。重排缓存承载区间状态，保留会话对象布局。故障沿用 finishEof，暂停和定位通过 clearInputs 隔离。
- ClockEstimator 持有独立 ClockMapper。宿主按区间投递样本。PresentationClock 在同步时计算同刻残差，按半衰期消减，查询不写回。显示下限与滤波值分开，避免负跳时累积债务。
- 帧参数和视觉状态由调用方持有。复用场景绘制主体，只替换 scene 参数，反馈用 SongClock::observe 观察真实歌曲位置，不更新缓存。只有归档策略沿用原绘制查询。无需改虚表、回放或平台 SDK。
- SyncMetrics 定长环形记录，停止采集后复制排序。校准用精确倍数表示半纳秒中位数和四分之一纳秒 MAD，排序放在控制路径。

## 独立复核后的处理

[规格 §9](spec.md) 关联 AC03、06、12、13、17、18。SampleHistory 在时间计算前区分无效、原样重复和新样本。重排路径独立保存设备时间对，区间切换时清空。FIFO 从 ClockMapper 取出当前锚点副本，避免为会话新增成员。elapsed 轨迹校验使用相同检查，重放仍须校验 position 和 anchor。预测超出歌曲时间有效范围时仅尝试一次回调时刻查询，不更新滤波状态。
