# XR1710G 文档中心

**简体中文** · [English](README.en.md) · [升级与首次使用](../README.md#flashing) · [更新日志](../CHANGELOG.md)

下载前请先[确认分区布局](../README.md#flashing)。查看当前速度请从生产版验收读起。历史报告的另一语言版本侧重方法、结果和局限，可切换到原文查看详细表格和补丁编号。

## 纯 AP 实测与技术报告

- [最新生产版 · 20270101-ab4b55cd 根治 WA StaRec PsCtrl 丢包与回归验证](XR1710G-20270101-ab4b55cd-WA-PS-MSDU.zh.md)
- [上一生产版 · 20261230-f1eb1e5d 吸收 YYH 261227 实机对照与冷机复测](XR1710G-20261230-f1eb1e5d-ABSORB-YYH.zh.md)
- [上一生产版 · 749c083d 52 轮吞吐、延迟、重启与未达标项](XR1710G-749c083d.md)
- [8 ms 空闲释放 v2 · 三态定时器与延迟对照](XR1710G-20261227-749c083d-NPU-AMSDU-AGEOUT-V2.zh.md)
- [空闲释放 v1 · 为什么不能在每次轮询后立即清空](XR1710G-20261227-21d922f5-NPU-AMSDU-AGEOUT.zh.md)
- [旧版 4280407a · 双频吞吐、Ping 与重传](XR1710G-20261226-4280407a-BENCHMARK.md)
- [接收中断掩码 · 前后基线与有效样本数](XR1710G-NPU-RX-IRQ-BENCHMARK.md)
- [NAPI 同核 · 跨核中断与聚合计数纠偏](XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md)
- [5 GHz 双机降速 · 关闭下行 OFDMA 的代价](XR1710G-MU-SLOWDOWN.md)
- [MT7996 和 NPU · 复位次序与失败处理](XR1710G-RESET-RECOVERY-HARDENING.md)
- [上游修复 · 温控、WTBL、NSS 和 LDPC](XR1710G-UPSTREAM-MT7996-HARDENING.zh.md)
- [早期固件对照 · 桥接卸载与中断分核](BENCHMARK_REPORT.md)
- [6 GHz 速率换算 · 物理层与 TCP 的区别](WIFI7_6GHZ_320MHZ_LIMIT_ANALYSIS.md)

[逐轮数据（CSV）](XR1710G-749c083d-runs.csv) · [硬件固件资料归档](../firmware-re/README.md)

## 相关平台资料

以下历史记录涉及不同设备和配置，阅读时请核对内核版本与机型。纯 AP 由上级路由器拨号，光接入与模拟语音功能属于其他机型。

- [二层桥接 · 原生 L2B 与路由 flowtable 的区别](airoha-bridge-flowtable-offload.md) · 中文
- [下游拨号 · 桥接 PPPoE 封装和 MTU](airoha-ppe-pppoe-bridge-offload.md) · 中文
- [桥接 PPPoE · 旧内核配置和验证条件](airoha-bridge-pppoe-offload-verification.md) · 中文
- [AN7581 时钟 · 沿用引导固件设置](an7581-cpu-clock-policy.md) · 中文
- [XG-PON · 重复中断与接收恢复计时](pon-rx-stall-recovery-20261108.md) · 中文
- [路由固件 · PPPoE 拨号后缺失默认路由](pppd-tdb-script-child-use-after-free.md) · 中文
- [XG2010G · 两个插座共用一条模拟线路](xg2010g-voice-debug.md) · English
