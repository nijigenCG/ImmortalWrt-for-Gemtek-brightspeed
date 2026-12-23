# ImmortalWrt for Gemtek XR1710G — Pure-AP Wi-Fi 7 Baseline

[中文说明](#中文说明) | [English](#english)

---

<a id="中文说明"></a>
## 中文说明

### 固件简介

本项目面向 **Gemtek XR1710G** 独立维护 **ImmortalWrt Pure-AP Wi-Fi 7 固件**，专注于高吞吐、低 CPU 占用的有线与无线二层桥接。设备采用 Airoha AN7581 四核 A53、MediaTek MT7996 三频 Wi-Fi 7 和双 10GbE RTL8261BE；项目提供固件发布、源码、配置、实测报告及刷写指南。

项目基于 Linux `6.18.60`（基线提交 `475b6b67ca`）维护纯 AP 配置、硬件卸载、无线驱动修复和稳定性改进。

- **预编译固件下载**：见本仓库 [Releases](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases)：
  - **最新双槽 A/B 签名版（推荐，需搭配 [`XR1710G-AB-Uboot v1.0.0`](https://github.com/nijigenCG/XR1710G-AB-Uboot/releases/tag/v1.0.0)）**：[`xr1710g-pure-ap-ab-20261222-52803aed`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-ab-20261222-52803aed)（`.tar` `SHA256: 277b43392b8b5d824a7e08d0b0ae646c9c7cdfe84807e117850c2b83eba6e6d1`）。
  - **最新单槽 `sysupgrade` 版（原版 U-Boot 适用，含 `fwtool` 元数据）**：[`xr1710g-pure-ap-20261222-52803aed`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-20261222-52803aed)（`.itb` `SHA256: b4fd7eab320baaf64f448dbd0a01ea530691822774a9548f941f2c85226a07b9`）。
- **Phase J (`P0+P1`) 在 Phase G 峰值吞吐引擎基础上新增的稳定性与诊断加固**：
  - **P0（`mt76` / NPU / RRO 稳定性大修）**：解包修复上游原双层包装未生效的 `128/129/132/134`（Full-Reset/L1 SER NPU 自愈）；加固 `126-v2` NPU RX 环防越界/防死锁；合入 `openwrt/mt76` 11 月 24 个核心修复（HW-RRO `qos_ctl` 修 CCMP 重放误丢包、GCMP-256/BIGTK PN 保护、TWT/MLD PS-sync 保护非 MLD IoT 设备、WTBL 竞态与 L1 SER 信道恢复）；合入 `yahuisme` `913`（NPU 多描述符 TXFREE 线性化防越界读）与 `914`（RRO 页面防泄漏）；移除风险死补丁 `133`。
  - **Phase J v3 (`20261211`, 5 GHz 默认优化与上游 `mt76` 精准回移)**：`03_wireless` 将 5 GHz (`radio1`) 默认主信道切至无邻居重叠的 UNII-1 **`44`**（`EHT160`、`txpower='30'` 保持不变），默认全关 VHT/HE/EHT 6 项 TX Beamformer（根除 MT7996 Band 1 Sounding 导致 5 GHz 全站锁死 `MCS 2`），修正 `background_radar='0'`；精准回移 5 项上游 OpenWrt/`mt76` 稳定性与诊断修复（`222` RX 头间隙越界丢弃 `a1b7ca9e`、`223` 固件加载超时释放信号量 `061fbf42`、`224` 清理 TX status 残留控制字段 `fae026e5`、`915` 适配 `913` 的 TX status 越界读防护 `2c244565`、`Makefile` 启用 `CONFIG_MAC80211_DEBUGFS` 暴露每终端 debugfs `789ea1cb`）。
  - **Phase J v2 (`20261126`, 开箱即用冷启动固化)**：内置 `/etc/rc.local`（冷启动自动生效 `npu_tx_band_map=2` + 四核 GICv3 IRQ 分流 `airoha_eth.4→CPU1` / `mt76-npu.0→CPU2` / `mt76-npu.1→CPU3`）；`03_wireless` 默认关闭 6 GHz `radio2` TX Beamformer（冷启动全程 `eBF: 0`，根除过夜 EHT Sounding 锁死并保留配置升级时安全自愈空白 `rc.local`）。
  - **P1（零报错开机与 10GbE / 射频运维增强）**：`procd/001` 协调 AN7581 28s 硬件看门狗彻底清零开机 `dmesg` 报错；`iwinfo 998/999` 修复 single-wiphy 分频段独立扫描与频率精确功率列表；主线 `844a34e63f` 启用 `arm,cortex-a53-pmu`；`747-02` + `9999-40` 支持 RTL8261BE 实报真实协商速率与 `ethtool -S` 29 项 GDM 硬件统计；清理双层死补丁 `929-03`。
- **设计理念**：只做极致稳定、低 CPU 占用的有线 ↔ 无线二层高速桥接 AP，不与上级软路由/光猫拨号抢 DHCP、路由、代理资源：
  - **完整保留硬件转发与 Wi-Fi 7 引擎**：
    - Airoha **NPU (`0.1111`)** + **PPE / PPE2 / L2B** 硬件转发，配合 **`bridger` eBPF 桥接加速器**（含 `cls_bpf` / `cls_flower` / `act_vlan`），实现无线 ↔ 有线二层流表纯硬件卸载。
    - `mt76` / `mt7996e` 三频 Wi-Fi 7（2.4G / 5G 160 MHz / 6G `320 MHz` EHT + `luci-app-mlo`），**6 GHz 完整支持 `30 dBm` 发射功率**；Phase G 新增运行时 **`npu_tx_band_map`**（支持把 5G/6G 上下行全切至 **PCIe0 Gen3 x2 `15.752 Gb/s`**）及 **EHT 320 MHz `STA_REC_BF` / `STA_REC_HE_V2` / RC-BF 同步修复**。
    - **精简纯 AP 管理与诊断**：`luci-base`（`luci-theme-bootstrap` 轻量网页管理）、`uhttpd`（HTTP `:80`）、`dropbear` SSH（`:22`）、最小化 `firewall4` 网桥防火墙、Airoha 硬件管理套件（风扇控制 `luci-app-airoha-fancontrol`、NPU `luci-app-airoha-npu`、恢复与出厂工具），内置 `iperf3`、`ethtool-full`、`iw`、`tcpdump`、`i2c-tools`。
  - **永久精简冗余路由器组件**：
    - 彻底移除 `ppp*`、`dnsmasq*`、`odhcpd*`、`kmod-nft-fullcone`、`luci-app-firewall`、`kmod-nf-nathelper`、`luci-theme-argon`、`ruby` 及所有 VPN / 代理 / DDNS / UPnP 插件，杜绝 DHCP 冲突与后台杂音。

---

### 迭代路线与各阶段提升总结

本项目坚持 **「单变量隔离 → A/B 双槽试运行 → A/B/A 实机交叉验证 → 仅合入有实测收益或零回归根因修复」** 的演进原则。

#### 1. 各阶段核心提升总览

| 阶段 / 版本 | 核心改动与根因修复 | 实测量化提升（一加 13 ↔ 10GbE `fnOS`） | 详细报告 |
| :--- | :--- | :--- | :--- |
| **Phase B v2**（纯 AP 基线） | 完整保留 Airoha NPU/PPE + `bridger` eBPF 二层卸载，移除路由/DHCP 冗余；修正 EHT320 Sounding 位移与 `max_amsdu_num=31` | 6 GHz DL 从传统无 `bridger` 固件的 `1.1–1.5 Gbps`（CPU 87%–94%）跃升至 **`2.36–2.71 Gbps`**，AP CPU 降至 **`~1%`** | [BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md) |
| **Phase G**（PCIe0 分流 + eBF 排障） | 新增 `npu_tx_band_map=2` 将 5G/6G 上下行全切至 PCIe0 Gen3 x2（`15.75 Gbps`）；修复 EHT320 BF/HE/RC 同步；定位 6G eBF 导致 MCS 7 锁速 | 6 GHz DL 突破 **`2.78–3.05 Gbps`**，UL 达 **`2.25 Gbps`**，摆脱 PCIe2 Gen2 x1 带宽瓶颈 | [BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md) |
| **Phase J v2 / v3**（冷启动固化 + 5G 默认优化） | 内置 `npu_tx_band_map=2`、四核 IRQ 分流、5G 信道 `44` + 5G/6G 默认关 TX BF；解包修复 `128/129/132/134` 及 24 项上游 `mt76` 修复；`procd` 协调看门狗清零报错；RTL8261BE `ethtool -S` 统计 | 6 GHz P1 **`3092 Mbps`**（0 重传）、P16 **`3497 Mbps`**（1s 峰值 `3649`），开机 `dmesg` **零报错**；根除 5G/6G 过夜 Sounding 锁死 MCS 2/7 | [BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md) |
| **多客户端规避 + 6G 发现**（`35267a92` / `588609d`） | NPU 构建默认 `dl_ofdma=0` 规避双机小包后 5 GHz 持续锁 MCS 2；6 GHz 默认启用固件卸载 `unsol_bcast_probe_resp_interval=20` TU | 彻底消除多客户端并发小包引发的 5 GHz 持续掉速；显著加快 Wi-Fi 6E/7 终端被动扫描发现 6 GHz SSID | [XR1710G-MU-SLOWDOWN.md](docs/XR1710G-MU-SLOWDOWN.md) |
| **`7c3da86a`**（NPU1 延迟中断 + 5 项底层修复） | `MT_RXQ_NPU1` 启用 `defer_hard_irqs=1` + `gro_flush_timeout=20µs`；WTBL 空口时间回绕保护；修正 `tx_retries` 计入 `tx_failed`；合并三频 `ALL_STA_INFO` MCU 轮询；修复 6G FILS/UBPR 标记 | 本机上行 `NPU1` 中断下降 **`99.94%`**、AP 平均 CPU 下降 **`40.5%`**；`mt7996e` 轮询中断下降 **`30%–40%`** | [提交 `7c3da86a`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/commit/7c3da86a) |
| **`7868b954`**（NPU RX IRQ 掩码根因修复 + 零开销诊断） | 移植上游 netdev `9999-41` 按 `NPU_IRQ_RX_MASK(q)` 屏蔽返回，防止清零对端队列中断；新增 `ba_state` / `txs_samples` 只读 debugfs 与 `RC/SMPS` 告警 | 同机位 `A1→B1→A2` 实测 6G DL 中位 **`+215 ~ +298 Mbps`**（`3037 Mbps`，90s 零掉速），5G DL **`+257 ~ +362 Mbps`**（`1540 Mbps`）且 `NPU0` 中断 **`-31% ~ -43%`** | [XR1710G-NPU-RX-IRQ-BENCHMARK.md](docs/XR1710G-NPU-RX-IRQ-BENCHMARK.md) |
| **`3c7eba3a`**（**M1 + M6**：`N01b` 同核亲和 + `D01` 统计纠偏） | `packet-steering.sh` 将 `napi/phy0-0` 的 `idx=8/9` 与 `mt76-npu.0/1` 硬中断同核绑定至 `CPU2 / CPU3`；回移 3 项上游统计修复（`9999j/k/l` 修正 A-MPDU 寄存器偏移、64 位 PER 与设备级 A-MSDU） | `B1→A→B2` 等权合并实测：6G DL **`IPI1` -90.3%**（`81,110.5 → 7,870.7`）、UL **`IPI1` -61.1%**（`24,372.5 → 9,492`）、4 核下行 CPU 净降 **`11.8%`**（`19.23% → 16.97%`，含 `CPU3 13.18%→1.27%` / `CPU2 4.02%→13.70%` 负载迁移）、吞吐持平（`-0.31% / +0.57%`）；还原真实 16 档聚合（`200+` 46%–68%）与芯片级 A-MSDU 分布 | [XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md](docs/XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md) |
| **`8bb54d61`**（**M2**：MT7996/NPU 复位与 L1 SER 加固） | 合入 `9999m`–`9999p`：延迟全复位 NPU NAPI 调度至重绑后、强校验 NPU stop 失败 fail-closed、L1 SER 超时平衡升级全复位、L1 SER 全程持 `wiphy_lock` | 稳态零开销，Slot B 零回归验收 DL `2939.2 Mbps`（`200+` 67.6%）；近场满载 `2.6–3.2 Gbps` 下并发 `TOS 0xb8` Ping 50 包 0 丢包、中位 **`5.59 ms` / p95 `10.44 ms`**（注：尚未做受控故障注入验收） | [XR1710G-RESET-RECOVERY-HARDENING.md](docs/XR1710G-RESET-RECOVERY-HARDENING.md) |
| **`ce0bee53`**（Slot A 备槽基线） | 8 项上游 MT7996 精准加固（`9999q`–`9999x`：温控 `throttle1`、信道 `survey` 负步长保护、WA QoS map 同步、变长 `ADM_STAT`、全复位保留 `vow_atf`、WA `0x7e0` 长度保护、`hw_key_idx` 写后校验、BF Sounding 槽位防泄漏）；修正镜像根目录 `0755` 权限 | `checkpatch` 0 error/0 warn；Slot A **隔夜 `22h 26m+`** 零断链、运行期零告警、`AER = 0/0`（冷启 2.4G 入桥后约 48s 偶发 1 次上游已知 `mt7996_mac_tx_free+0x76c` `WARN_ON_ONCE`，详见下文 `T02` 审计）。候选 10s 短测 DL P8 `3661.9` / UL `2221.3 Mbps`；2026-12-21 固定机位 30s 稳态基线 DL P4 **`2934–2949`** / P8 **`3048–3100 Mbps`** | [XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md) |
| **`387653bd`**（Slot B 备槽基线） | **`C02` 首批 4 项零热路径安全加固**（`9999y`–`9999zb`，`PKG_RELEASE=13`：温控 sysfs 写持锁、probe 失败硬件清理、NPU RX 初始化失败 DMA/NAPI 清理、RX 首分片以太网头长度边界防护）+ **`scripts/check-firmware-artifacts.sh` CI 门禁**（自动校验 `.itb` `rootfs-1` `0755 0/0` + SquashFS XZ 零 BCJ） | `checkpatch` 0 error/0 warn、`mt76.ko` `.text` 字节级零变化；Slot B 转正实测 DL P8 **`3333.5`** / UL P8 **`2859.9 Mbps`**（`0xb8` 0% 丢包、三频温控回写 OK、`AER=0/0`、该次启动零告警）；**Slot B `387653bd` 探索性 `W05` 600s 长测**（`ph -40 / AP -52 dBm`，前测三轮 `2946–2972 Mbps` 未满 3000 门限）：均速 **`2952.34 Mbps`**（`206.22 GiB`、重传 `65.9/GiB`、首尾分钟 `-0.97%`、`0/600` 秒 `<2500 Mbps`、Band 2 `HW PER 1.19%`、`200+ 77.8%`、全芯片 `7-MSDU 99.0%`、首尾 `0xb8 200/200` 0% 丢包、`phy0.2 58→65°C` 零降频） | [XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md) |
| **`52803aed`**（**最新生产基线，Slot A 已转正**） | **`C02b + C02c` 4 项上游 dup-WTBL 与对端 NSS/LDPC 加固**（`9999zc`–`9999zf`，`PKG_RELEASE=14`：复位后按 `MT7996_WTBL_SIZE` 重设 dup WTBL、隔离 station WCID 防撞 dup WTBL、按对端 `rx_nss` 截断 HE/EHT MCS 映射、按位屏蔽 STA rec TLV LDPC；暂缓热路径 `2ca4d4280c`） | `checkpatch` 0 error/0 warn、`mt76.ko` & `mt76-connac-lib.ko` `.text` 字节级零变化；Slot A 独立试验（`C02b` DL `2905.7` / UL `2452.5`；`C02c` 静止复测 DL `3300.6` `0xb8 39/40` 丢 1 包 `max 51.6 ms` / UL `2291.4` `30/30`）；Slot A 10s 转正（第 6 轮通过，DL `3020.94` / UL `2403.95`，次日 `logcat` 证实该轮 5621 次重传源于锁屏 10s 熄屏 RTO）；**2026-12-23 过夜 `9h 03m` 零断链 + 无熄屏复测**：`DL P8` 3×30s **`2897.1 / 2925.2 / 2979.6 Mbps`**（均值 `2934.0`、极差 `2.81%`、重传 `64.5–80.9/GiB`、`0xb8 120/120` 0% 丢包）、**Slot A 探索性 600s 长测** `2719.71 Mbps`（`189.97 GiB`、`87.5/GiB`、`0xb8 300/300` 0% 丢包、`0x00` `p95 229–231 ms`、第 7–8 分钟瞬降 `NSS 1` 后自恢复至 `2965/2913 Mbps`、`AER=0/0`、当前启动零告警）；Slot B 保留干净 `387653bd` | [XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md) |

> **严格实测淘汰机制**：同样经过隔离构建与实机 A/B/A 验证但未见净收益、证伪或引入退化的候选均已明确淘汰，不进入主干（例如 `P01a/P01b`、`N01a`、`W02` VoW DWRR 反转在 6G 下行掉速、`H01a` 引入 `probe` 阻塞与短 PPDU 退化、`L01-diag` 修改 MT7996 HW-RRO `flush_timeout=128/32/8` 对满载 `TOS 0x00` 尖峰零变化）。
>
> **2026-12-21 ~ 2026-12-23 审计勘误与深度实证补充**：
> - **启动期 `mt7996_mac_tx_free` 边界检查告警（`T02`，列为未决 P0 跟踪项）**：跨版本（`7868b954` / `ce0bee53` / `387653bd` / `52803aed`）在 2.4 GHz `phy0.0-ap0` 入桥转发后约 `48s` 偶发 1 次 `WARN_ON_ONCE`（正式模块 `+0x76c/0x890`、独立 `C02c` 模块 `+0x7a0/0x8cc`，反汇编均落在 `mt7996/mac.c` 剩余不足 4 字节解析边界检查；`52803aed` 6 次试启动中出现 `2/6`、`387653bd` 5 次回滚出现 `3/5`；当前运行中的 `52803aed` 过夜启动未触发）。现有两份可推算 `64 B` 寄存器快照与 NPU `0.1111` 反汇编显示启动期存在截断事件，但尚不足以彻底排除 NPU、驱动处理或令牌回收因素，`WARN_ON_ONCE` 亦无法统计重复次数；验收脚本现已按精确启动 ID/偏移单列已知基线并对未知 `WARNING` 严格阻断。
> - **满载非 PPE 慢路径延迟归因更正（`Q01` + `Q02`）**：
>   - 先前 Win11 样本分组更正：`155` 个 `UDP` 应答由并发组 `125`（`70 + 55`）与独立串行抓包轮 `30` 组成；另一次未绑定 TCP `55` 包最大仅 `7.49 ms`。
>   - 2026-12-22 在一加 13 上执行独立非阻塞 6 类并发探针（`320` 包/类、`73 / 137 / 200 ms` 三档间隔扫描）+ 单流隔离 + `TCP TS val` 抓包，**撤回 12/21“已排除 AP 侧、归因高通 L4”的旧判断**：`tcp_new_connect` 的 `p95` 严格跟随非 PPE 上行包间隔（`73 ms → 22.04 ms`、`137 ms → 85.57 ms`、`200 ms → 149.23 ms`，`80/320 >100 ms`），而已绑定 `tcp_persist_bound` 三档均 `0/320 >100 ms`（`p50 4.79–5.56 ms`）；该规律在 5 GHz Band 1（`DL P8 1288.98 Mbps`，`150` 包/类）以相近数值复现。
> - **`9999b` 实机 A/B/A 对照与非 PPE 长尾现状**：在 Slot B 同关联免重启执行 `9999b` 单变量 `A1 ON → B1 OFF → A2 ON → B2 全关` 对照：普通 `ICMP 0x00` `p95` 为 `215 / 221 / 218 / 215 ms`（`>100 ms` 分别为 `8/45`、`25/45`、`21/45`、`20/45`），关闭后长尾仍在且 `NPU1` 中断增加 `+28%`，因此**支持继续保留 `9999b`**；驱动级抓拍显示 `ICMP 0x00/0xb8`、`UDP` 与未绑定 `TCP` 共享 `q=20 / srcp=23 / crsn=14` 元数据，但相同硬件队列标签尚不能单独确定等待发生位置（非高通终端复验仍待补齐）。
> - **机位距离相关实验（`W03`）、TCP/UDP 双层观察（`W04`）与 Slot B / Slot A 600s 探索性长测（`W05`）**：
>   - `fnOS` 对 `192.168.3.0/24` 锁定 `congctl lock cubic`。极近场慢组（`ph -17 dBm`，旧 Slot A 三轮均值 `1203.2 Mbps`）下，Mac 10GbE `3000M UDP` 实收 `2653.69 Mbps` 但伴随 **`11.54%` UDP 丢包**（非无损容量）。将手机移离 AP 后，Slot B `387653bd` 在健康机位测得 `3×30s DL P8 = 2948.8 / 2945.5 / 2972.0 Mbps`（均值 `2955.43`、极差 `0.90%`），并完成**探索性 600s 长测**（前测三轮低于 3000 门限）：均速 **`2952.34 Mbps`**（`206.22 GiB`、重传 `65.9/GiB`、首尾分钟 `-0.97%`、`0/600` 秒 `<2500 Mbps`、Band 2 `HW PER 1.19%`、`200+ 77.77%`、全芯片 `PLE 7-MSDU 98.98%`、首尾 `0xb8 200/200` 0% 丢包、`phy0.2 58→65°C` 零降频）。因未做同固件同关联“原位→移位→原位”往返对照且极近场冷启也曾达 `3.3 Gbps`，目前仅确认**位置与稳态吞吐强相关**，不做过度归因。
>   - 2026-12-23 在当前生产 **Slot A `52803aed`**（过夜 `9h 03m` 零重连）完成双端 JSON 复测：经 `logcat -b events` 毫秒对齐查明昨晚 10s 转正中 `5621` 次重传系 `KEYCODE_WAKEUP` 触发 ColorOS 锁屏 10s 自动熄屏（`screen_toggled:0`）引发的单秒 8 流同步 RTO；无熄屏干扰下 `DL P8` 3×30s 实测 **`2897.11 / 2925.16 / 2979.62 Mbps`**（均值 `2933.96`、极差 `2.81%`、重传 `64.5–80.9/GiB`、`0xb8 120/120` 0% 丢包）、`DL P4` R2/R3 `2910.30 / 2936.67 Mbps`（`23.8–26.7/GiB`，R1 有单次中段抖动降至 `2320.01`）；**Slot A 探索性 600s 长测**实收 **`189.97 GiB`**、均速 **`2719.71 Mbps`**（`87.46 retx/GiB`、第 7–8 分钟瞬降 `NSS 1` 至 `2213/2236 Mbps` 后第 9–10 分钟自恢复至 `2965/2913 Mbps`、首尾分钟 `+8.49%`、Band 2 `HW PER 5.03%`、`200+ 62.80%`、`0xb8 300/300` 0% 丢包、`0x00` `p95 229–231 ms`、零重关联、`AER=0/0`、当前启动零告警）。5 GHz `Q02` 完整矩阵因 Win11 离线且一加 13 出现主动回切 6 GHz（单次 `uid=0` 操作尚不能指认常驻守护进程）留待独立客户端补齐。

#### 2. 底层深度优化迭代路线（四阶段 / M1–M10）

```text
第一阶段：建立可信观测与复位安全底座
  [✅ 已完成]      M1  驱动统计纠偏（A-MPDU 寄存器偏移 / 64 位 PER / 设备级 A-MSDU 原始分子分母 / survey / 温控 / 原生 NTP 同步）
  [🔄 进行中 60%]  M2  复位与恢复加固（C02 全部 8 项安全修复 9999y–9999zf 已合入；T02 跨版本启动期 TXFREE 仍为未决 P0；受控故障注入待专项窗口）

第二阶段：无线收发与调度瓶颈治理
  [🔄 进行中 80%]  M3  A-MPDU / A-MSDU / Block Ack 聚合效率（Slot B 600s 2952.3 Mbps / Slot A 600s 2719.7 Mbps 探索性长测完成；L01-diag 已证伪）
  [🔄 进行中 45%]  M4  速率控制（RA / MCS 10–13）、同固件同关联距离往返对照与安全恢复 Beamforming 研究
  [🔄 进行中 70%]  M5  mac80211 / VoW / WMM 与非 PPE 慢路径时延（9999b 保留；非 PPE 200 ms 长尾尚未解决，待非高通终端复验与进一步定位）

第三阶段：硬件转发数据面与闭源固件挖掘
  [🔄 进行中 80%]  M6  NPU / PPE / WDMA 数据面（已落地 PCIe0 分流、NPU RX IRQ 掩码、NPU1 延迟中断、NPU NAPI 同核对齐；9999b 实机对照保留）
  [⏳ 待深入]      M7  QDMA / PCIe0 & PCIe2 链路、DMA 缓存与 Page Pool 精细调优
  [🔄 审计推进中]  M8  NPU RV32 与 MT7996 WM/WA 固件审计（0.1111 Core 3/4/5/6 反汇编完成；确认 NPU 2026-01-30 / WM 20260721 为最新公开版）

第四阶段：射频极限与长期工程交付
  [⏳ 待深入]      M9  射频校准、温控占空比联动、Win11 唤醒后 5 GHz 完整矩阵（Q02）与非高通 Wi-Fi 7 终端交叉复测
  [🔄 持续滚动]    M10 双槽生产验证、主干合并与单槽/双槽同步 Release（当前生产基线：Slot A 52803aed 已过夜 9h+ 零告警，Slot B 保留干净 387653bd；CI 根权限+零BCJ门禁已落地）
```

---

### 实测对比测试总结（一加 13 6 GHz `320 MHz` ↔ 10GbE `fnOS`）

完整测试环境、多功率矩阵（`30/24/22/20 dBm`）、Phase G 6 GHz eBF 锁死 `MCS 7` 排查与 PCIe0 分流实测分析请见：[docs/BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md)。

| 固件版本 | 内核 | `bridger` 二层卸载 | 6 GHz 发射功率 / 关键调优 | PPE 绑定数 (`ppe_bnd`) | AP CPU 占用 (`cpu0` / 峰值核) | 下行 `P1` / `P4` / `P16` (Mbps) | 上行 `P1` / `P4` / `P16` (Mbps) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **本 Pure-AP (`Phase J v2`, 20261126 冷启动)** | `6.18.60` | **开启** (`cls_bpf`/`cls_flower`/`act_vlan`) | **`30.00 dBm`** / `map=2` + **四核 IRQ** + **6G `eBF=0` 开箱内置** | **`4 ~ 34`** | **`~1%`** (硬件全卸载，**`dmesg` 零报错**) | **`3092`** (`CUBIC`, `0` 重传) / **`3193`** (`P8:` **`3448`**) / **`3497`** (`1s:` **`3649`**) | — / **`3124`** / **`3312`** (`P8`, `1s:` **`3622`**) |
| **本 Pure-AP (`Phase G`)** | `6.18.60` | **开启** (`cls_bpf`/`cls_flower`/`act_vlan`) | **`30.00 dBm`** / `npu_tx_band_map=2` + `radio2 eBF=0` | **`4 ~ 34`** | **`~1%`** (硬件全卸载) | `1890` / **`2780 ~ 3050`** / **`2819 ~ 3050`** | — / **`2245`** (`MCS 10 = 61.6%`) / — |
| **Pure-AP (`Phase B v2`)** | `6.18.60` | **开启** | `30.00 dBm` / `-42 dBm` | `4 ~ 34` | `0.46% ~ 1.62%` (峰值 `12.5%`) | `1793` / `2364 ~ 2453` / `2633 ~ 2713` | `1594` / `1808 ~ 1848` / `1890 ~ 1914` |
| **YYH (`xr1710g_260831`)** | `6.18.44` | **缺失** | `30.00 dBm` | `0` | `86.7% ~ 94.0%` (`cpu0` 跑满) | `42` / `1400` / `1457` | `793` / `775` / `793` |
| **`xmiqz` LEDE (`R26.11.6`)** | `6.18.60` | **缺失** (`cls_flower`/`act_vlan` 缺失) | 被 `US` 锁死 **`12.00 dBm`** / `-58 dBm` | `0` | `74.4% ~ 94.2%` (`cpu0`/`cpu2` 跑满) | `44` / `1066` / `924` (复测 `1145`) | `792` / `808` / `799` |

**核心结论**：
1. **纯 AP 下 `bridger` + Airoha PPE 决定性能天花板**：在二层网桥纯 AP 模式下，`YYH` 和 `xmiqz` LEDE 均因缺少 `bridger` 与 `tc` 卸载模块导致 `ppe_bnd = 0`，无线↔有线转发全部压在 AN7581 `cpu0` 软中断上（87%–94% 满载），速率直接腰斩到 `1.1–1.5 Gbps`；本基线版全程硬件直通，AP CPU 仅 **`~1%`**。
2. **Phase G 推荐运行时调优（稳定冲上 `3.05 Gbps` DL / `2.25 Gbps` UL）**：
   - **PCIe0 Gen3 x2 分流持久化（`npu_tx_band_map=2`）**：将 5G + 6G 上下行全切至 PCIe0 Gen3 x2（`15.752 Gb/s`），仅留 2.4G 在 PCIe2 Gen2 x1（`4.000 Gb/s`）：
     ```sh
     cat /etc/modules.d/mt7996e
     echo 2 > /sys/module/mt7996e/parameters/npu_tx_band_map
     /etc/init.d/bridger restart
     ```
   - **6 GHz 关闭设备级 eBF（避免一加 13 触发 `EHT: 1` 后锁死 `MCS 7`）**：
     ```sh
     uci set wireless.radio2.eht_su_beamformer='0'
     uci set wireless.radio2.eht_mu_beamformer='0'
     uci set wireless.radio2.he_su_beamformer='0'
     uci set wireless.radio2.he_mu_beamformer='0'
     uci commit wireless && wifi reload radio2
     ```
3. **配合服务端 `BBR + fq + 16 MB` 缓冲效果最佳**：内网有线服务端（如 NAS / 宿主机）开启 `BBR + fq` 与 `16 MB` `wmem/rmem/tcp_wmem` 后，6 GHz Wi-Fi 7 可稳定发挥全速。

---

### 源码改动明细（相比基线 `475b6b67ca`）

#### Pure-AP 启动和无线转发（部分改动已实测）

- **MT7996 上游第三批 dup-WTBL 与对端 NSS/LDPC 加固（`9999zc`–`9999zf`，Slot A 实机验证转正）**。`mt76`（`PKG_RELEASE=14`）回移 4 项经 Slot A 独立验证的上游 `openwrt/mt76` 修复：`9999zc`（`2640e666bd`，整芯片复位后按 `MT7996_WTBL_SIZE` 重设 80 槽 duplicate WTBL 区间）、`9999zd`（`7b0f303b12`，将 station WCID 上限隔离在 dup WTBL 区间之外，避免冲突同时保留 PPE 硬件绑定）、`9999ze`（`dd70a38d1f`，按对端 `rx_nss` 截断 HE/EHT MCS 映射）与 `9999zf`（`4fe0a8453c`，在 `mt7996_mcu_sta_{ht,vht,he}_tlv` 按位屏蔽 LDPC 能力字段，保持 `iw phy0 info` / `hostapd` 正常启用 `he_ldpc`）。暂缓会改动 `mt76_tx()` 热路径的 `2ca4d4280c`（`mt76.ko` 与 `mt76-connac-lib.ko` `.text` 字节级零变化）。Slot A 经 10s 双向转正（`DL 3020.94 / UL 2403.95 Mbps`）并稳定过夜 `9h 03m` 零断链后，于 2026-12-23 在无熄屏干扰下复测 `DL P8` 3×30s `2897.1 / 2925.2 / 2979.6 Mbps`（重传 `64.5–80.9/GiB`、`0xb8 120/120` 0% 丢包）及探索性 600s 长测 `2719.71 Mbps`（`189.97 GiB`、`87.5/GiB`、`0xb8 300/300` 0% 丢包、`0x00 p95 229–231 ms`、`AER=0/0`、当前启动零告警；注：三频实机功率保持 `28/30/30 dBm`，受控整芯片复位恢复与 OMN 专项验证仍待维护窗口补充）；Slot B 保持干净的 `387653bd` 备槽。详见[上游加固验证记录](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md)。
- **MT7996 上游第二批安全加固（`9999y`–`9999zb`）与构建门禁（Slot B 实机验证转正）**。`mt76`（`PKG_RELEASE=13`）回移 4 项零数据热路径风险的上游 `openwrt/mt76` 修复：`9999y`（`6e50dcb862`，`mt7996_thermal_temp_store()` 持 `dev->mt76.mutex` 保护温控 disable/enable 序列）、`9999z`（`53797392c9`，probe 失败路径安全停机回收 NAPI/MCU/token/DMA/RRO，适配本地补丁 `132` 位域 `hw_init_done`）、`9999za`（`c876420450`，提前初始化 TX NAPI 并在 NPU RX 队列初始化失败时禁用 RX NAPI + 清理 DMA）与 `9999zb`（`025dd5b2d9`，RX 首分片 `mt76_connac2_reverse_frag0_hdr_trans()` 校验 `skb_headlen` 防截断帧 panic）；同步加固 `scripts/check-firmware-artifacts.sh` 自动校验单槽 `.itb` 的 `rootfs-1` 为 SquashFS XZ 零 BCJ 且根目录 `drwxr-xr-x 0/0`。生产 Slot B 实机转正实测 6 GHz 320 MHz 下行 `3333.5 Mbps` / 上行 `2859.9 Mbps`、并发 `0xb8` Ping 0% 丢包、三频温控回写 OK、`AER = 0/0`、`dmesg` 零告警；Slot A 原样保留干净的 `ce0bee53` 备槽。详见[上游加固验证记录](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md)。
- **MT7996 / NPU 复位与异常恢复路径加固（Slot B 实机零回归验证采纳）**。`mt76`（`PKG_RELEASE=11`）新增 4 项异常恢复加固补丁：`9999m`（整芯片复位延迟 NPU RX NAPI 轮询至 `__mt7996_npu_hw_init()` 成功之后）、`9999n`（DMA 环与 token 回收前强制确认 `__mt7996_npu_hw_stop()` 成功，失败耗尽时 fail-closed）、`9999o`（适配上游 `0508c864`，L1 SER 超时/看门狗/NPU 恢复失败时安全平衡 NAPI 并升级整芯片全复位，避免抢跑 `dump_work`）、`9999p`（适配上游 `e246c9cd25`，L1 SER 期间按 `wiphy_lock -> dev->mt76.mutex` 锁序对称加解锁保护信标与接口遍历）。Slot B 实机 6 GHz 320 MHz 验收下行 `2886.7 / 2939.2 Mbps`（`200+` 大聚合 `67.6%`、`PER 1.76%–1.82%`、`VO ping p95 17.67 ms`、`IPI1 6.4k–8.1k`），满载前后 `dmesg` 零告警、`AER = 0/0`。详见[复位加固验证记录](docs/XR1710G-RESET-RECOVERY-HARDENING.md)。
- **MT7996 上游控制面、温控与可靠性加固（Slot A 实机验证与隔夜浸泡采纳）**。`mt76`（`PKG_RELEASE=12`）新增 8 项零数据热路径风险的上游 `openwrt/mt76` 补丁：`9999q`（温控占空比事件，修通 `hwmon throttle1`）、`9999r`（信道 survey 负步长保护）、`9999s`（WA DSCP 映射同步等待，防 L1 SER 丢映射）、`9999t`（`ADM_STAT` 变长步长防跨站污染）、`9999u`（全复位保留 `vow_atf`）、`9999v`（WA 命令 `0x7e0` 长度保护防缓冲泄漏）、`9999w`（密钥安装成功后再写 `hw_key_idx`）与 `9999x`（终端离线与切频时释放 BF Sounding 槽位）。候选短测下行 `3469.6 / 3631.7 / 3661.9 Mbps`（峰值 `3693.1 Mbps`、并发 `0xb8` Ping 35/35 中位 `9.92 ms` / p95 `16.36 ms`）、8 流上行 `2221.3 Mbps`；生产转正抽测下行 `2036.9`（`PER 7.08%`、`0xb8` Ping 35 发 34 收 / 2.9% 丢包）/ `3126.0`、上行 `1999.8 Mbps`；2026-12-21 隔夜浸泡 `22h 26m+` 零断链、运行期零告警、`AER = 0/0`（冷启 2.4G 入桥后约 48s 偶发 1 次上游已知 `mt7996_mac_tx_free+0x76c` `WARN_ON_ONCE`，详见 `T02` 披露），同机位 30s 稳态基线（5 轮无扫描）下行 P4 `2934–2949` / P8 `3048–3100 Mbps`。详见[上游加固验证记录](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md)。
- **NPU NAPI 线程同核对齐与 MT7996 聚合统计修复（实机 A/B/A 验证采纳）**。`airoha-an7581-mt7996-board`（`PKG_RELEASE=4`）更新 `packet-steering.sh`，按数字 TID 升序将 `MT_RXQ_NPU0/1`（16 条 `napi/phy*` 线程中的 `idx=8/9`）与硬中断 `mt76-npu.0/1` 共同固定到 `CPU2` / `CPU3`（拓扑变化时自动回退原轮询），实机 6 GHz 320 MHz 10GbE `B1 → A → B2` 等权合并对照下行 `IPI1` 下降 **90.3%**（`81,110.5 → 7,870.7`）、上行 `IPI1` 下降 **61.1%**（`24,372.5 → 9,492`）、AP 4 核下行 CPU 净降 **11.8%**（`19.23% → 16.97%`，其中 `CPU3 13.18%→1.27%` 迁移至 `CPU2 4.02%→13.70%`）且吞吐持平（`-0.31% / +0.57%`，单轮普通 Ping 样本不作长期承诺）；`mt76`（`PKG_RELEASE=10`）回移 3 项上游统计修复（`9999j` 修正 A-MPDU 寄存器基址 `MIB_TRDR0 0xa24` 并补全 16 档 debugfs、`9999k` 扩展 TX MPDU/A-MSDU 计数至 64 位修复 PER 溢出、`9999l` 将读清零 PLE A-MSDU 汇总改为设备级保护统计）。详见[实测报告](docs/XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md)。
- **Airoha NPU RX 中断掩码修复与 MT7996 零开销诊断（实机 A/B/A 交叉验证采纳）**。内核新增 `target/linux/airoha/patches-6.18/9999-41-net-airoha-npu-acknowledge-only-requested-wlan-rx-irq.patch`（移植上游 netdev 修复：`airoha_npu_wlan_irq_status_get()` 按 `NPU_IRQ_RX_MASK(q)` 屏蔽返回，防止服务 RX 队列 0 时误清队列 1 中断）；`mt76`（`PKG_RELEASE=9`）新增 3 项零数据面开销诊断补丁：`9999g`（慢路径 RC/SMPS MCU 更新失败限频告警）、`9999h`（只读 station debugfs `ba_state`）、`9999i`（只读 station debugfs `txs_samples`）。一加 13 万兆同机位 `A1 → B1 → A2` 对照实测 6 GHz 下行中位值 `2739 / 2822 → 3037 Mbps`（90 秒零掉速），5 GHz 下行 `1283 / 1178 → 1540 Mbps` 且 NPU0 中断下降 31%–43%，上行与本机收包无回退；完整数据见[实测对照报告](docs/XR1710G-NPU-RX-IRQ-BENCHMARK.md)。
- **MT7996 / NPU 底层收发与统计优化（实机验证采纳）**。`mt76`（`PKG_RELEASE=8`）新增 5 项已逐项实机验证的底层修复与优化：① 为 MT7996 `MT_RXQ_NPU1` 启用 NAPI `defer_hard_irqs=1` 与 `gro_flush_timeout=20000 ns`（实测本机上行 NPU1 中断下降 99.94%、AP 平均 CPU 下降 40.5%）；② WTBL 空口时间出现负增量时重选窗口复读并独立钳位，消除 32 位回绕式异常跳变；③ 修正 `tx_retries` 被重复累加进 `tx_failed` 的统计错误；④ 合并三频 watchdog 重复发送的设备级 `ALL_STA_INFO` MCU 查询至约 500 ms 一组（实测 `mt7996e` 中断下降 30%–40%）；⑤ 修正 6 GHz 同时下发 FILS/UBPR 变更时的 `inband_discov` 帧类型标记错配。
- **6 GHz 主动广播探测响应（`unsol_bcast_probe_resp_interval=20`）**。`wifi-scripts` 新增 `unsol_bcast_probe_resp_interval`（`0..20` TU）配置项，并在驱动支持 `NL80211_EXT_FEATURE_UNSOL_BCAST_PROBE_RESP` 时，为可见且非 MBSSID 非发送态的 6 GHz AP 默认启用 `20` TU 主动广播探测响应（由 MT7996 固件卸载发送，同时在 2.4/5 GHz RNR 中置位对应标志），加快 Wi-Fi 6E/7 终端被动扫描发现 6 GHz 热点。自动跳过隐藏 SSID 与手动配置 `fils_discovery_max_interval` 的场景，避免冲突；如需关闭可设 `uci set wireless.<iface>.unsol_bcast_probe_resp_interval='0'`。
- **5 GHz 持续降速规避**。XR1710G Pure-AP 的 NPU 构建在加载模块时设置 `dl_ofdma=0`。双机小包下行曾使多个 5 GHz 终端持续停在 MCS 2。该设置在三频关闭下行 OFDMA，可能降低密集终端的调度效率。它不改变上行 OFDMA、功率或带宽。适用范围、恢复方法与未触发故障的对照见[实测记录](docs/XR1710G-MU-SLOWDOWN.md)。

- `mt7996e` 加载时就设置 `npu_tx_band_map=2`，让 5 GHz 和 6 GHz 在 `bridger` 启动前使用 PCIe0。旧模块配置仍可由 `rc.local` 补设。
- 无线 NPU 每轮 NAPI 轮询集中提交收到的包。进入 CPU 的流量使用 32 位哈希进行 RPS 分流，PPE 查询保留原流表编号。硬件直通流量不经过这一步。
- 单链路终端断开时，驱动通知 NPU 清理终端状态。`bridger` 同步清理过期转发规则。`mt76` 回移了省电终端保活、MLO 链路切换和 6 GHz 发现帧等修复。
- Pure-AP 升级备份包含 `/etc/config/wireless` 时，板级默认配置不会覆盖已保存的无线设置。全新安装仍默认使用 5 GHz 信道 44、EHT160 和 30 dBm。

#### 此前的改动

1. **修复上游内核及 `mt76` 补丁构建缺陷（`9999-16`、`126` & `9995`）**
   - 内核：`target/linux/airoha/patches-6.18/9999-16-net-airoha-ppe-debugfs-forward-decl-flow-stats-available.patch` — 为 `airoha_ppe_debugfs.c` 补充 `airoha_ppe_flow_stats_available()` 前置声明，解决 GCC 14.4 编译报错。
   - 无线：`package/kernel/mt76/patches/126-mt76-npu-fix-rx-ring-handling.patch` & `9995-wifi-mt76-mt7996-advertise-beacon-protection.patch` — 修正 hunk 计数与上下文。
2. **纯 AP 配置与包依赖解耦（`1710-ap-only.config`）**
   - `package/emortal/default-settings/Makefile`：`+luci` → `+luci-base`，脱离完整路由 UI 仍保留中文与基础设置。
   - `package/network/config/firewall4/Makefile`：移除硬编码 `+kmod-nft-fullcone` 依赖；停用坏损 `argon` footer 补丁，启用独立 `1710-ap-only.config` 并集成 `iperf3`。
3. **MT7996 Phase B 驱动调试与 EHT320 / AMSDU 修复（`9996` & `9997`）**
   - `9996-wifi-mt76-mt7996-debugfs-txpower-sku-and-bf-backoff-ctrl.patch`：在 `/sys/kernel/debug/ieee80211/phy0/mt76/` 增加运行时动态开关 `sku_power_ctrl` 与 `bf_backoff_ctrl`（默认 `1`，支持免重启调优）。
   - `9997-wifi-mt76-mt7996-fix-eht320-sounding-dim-and-amsdu-num.patch`：修复 `mt7996_mcu_sta_bfer_eht()` 中 320 MHz EHT Sounding Dimension 位移（`<< 2` 替代错误的 `<< 1`），并将 `amsdu->max_amsdu_num` 从 `8` 提升至 `31`。
4. **MT7996 Phase G NPU PCIe0 分流与 EHT320 BF/HE/RC 修复（`9998` & `9999`）**
   - `9998-wifi-mt76-mt7996-npu-6g-pcie0-wdma0.patch`：为 `mt7996e` 新增 `0644` 运行时模块参数 `npu_tx_band_map`（`0=原厂默认`, `1=6G->PCIe0`, `2=5G+6G->PCIe0` Gen3 x2 `15.752 Gb/s`），配合 `/etc/init.d/bridger restart` 免重启即时生效。
   - `9999-wifi-mt76-mt7996-fix-eht320-bf-he-bw320-and-rc-sync.patch`：修复 `mt7996_mcu_sta_bfer_eht()` 的 BW320→BW160 `fallthrough` 维度填充、`ncol <= nrow` 钳位与 `ng16`/`codebook` 字段解析；修复 `mt7996_mcu_sta_he_tlv()` 遗漏 `IEEE80211_STA_RX_BW_320` 分支；修复 `mt7996_mcu_add_rate_ctrl()` 变更时同步 `STA_REC_BF`；新增精简 `STA_REC_BF` 诊断日志。

---

### 刷写与使用指引

#### 1. 全新刷入后的出厂默认配置（不保留配置 / `sysupgrade -n`）

| 项目 | 默认值 | 说明 |
| :--- | :--- | :--- |
| **管理后台地址** | `http://192.168.50.1` | 静态 IP `192.168.50.1/24`（子网掩码 `255.255.255.0`），主机名 `XR1710G`，SSH 端口 `22` |
| **登录用户名 / 密码** | `root` / **空（无密码）** | LuCI 网页与 SSH 均支持空密码首次登录，**登录后请第一时间修改密码** |
| **默认网口分工** | LAN：`lan2`、`lan3`、`lan4`（`br-lan`）<br>WAN：`wan`（独立 DHCP 客户端） | 默认防火墙拒绝 WAN 口入站，**首次配置请连 `lan2`/`lan3`/`lan4` 或默认 Wi-Fi，不要先插 `wan` 口** |
| **DHCP 服务** | **已彻底移除（无 DHCP 服务端）** | 电脑/手机刚刷完连网线或 Wi-Fi **不会自动获取 IP**，需先手动配置 `192.168.50.x/24` 静态 IP |
| **默认 Wi-Fi（国家码 `US`）** | 2.4G：**`ImmortalWrt-2G`**（`WPA2-PSK` / `HE20` / 自动信道 / `28 dBm`）<br>5G：**`ImmortalWrt-5G`**（`WPA2/WPA3` / `EHT160` / 信道 `44` / `30 dBm`，默认关闭 TX `VHT/HE/EHT BF`）<br>6G：**`ImmortalWrt-6G`**（`WPA3-SAE` / `EHT320` / 信道 `37` / `30 dBm`，默认关闭 TX `eBF`） | **三频统一初始无线密码：`12345678`**；首次登录后请及时修改 SSID 与无线密码 |

> **关键提示**：由于本固件永久精简了 `dnsmasq` 与 `odhcpd`，全新刷机重启后**必须给电脑或手机手动指定静态 IP**（例如 IP `192.168.50.10`、子网掩码 `255.255.255.0`，网关留空或填 `192.168.50.1`），然后通过网线接入 `lan2`/`lan3`/`lan4`（或连接上述默认 Wi-Fi），即可打开 `http://192.168.50.1` 或 `ssh root@192.168.50.1` 进入管理界面。

#### 2. 首次上线配置为 Pure-AP（四口全桥接二层 AP）

完成以下几步后，即可把全部 4 个网口（双 10GbE `wan`/`lan2` + 双 1GbE `lan3`/`lan4`）合并为同一个二层网桥，接入你的主路由：

**方式 A：通过 LuCI 网页配置（推荐新手）**
1. 电脑手动配静态 IP `192.168.50.10/24`，网线接 `lan2`/`lan3`/`lan4`（或连默认 Wi-Fi `ImmortalWrt-5G`，密码 `12345678`），访问 `http://192.168.50.1`，用户名 `root`、密码留空登录。
2. **设置登录密码**：进入「系统 → 管理权」，设置 `root` 密码并保存。
3. **关闭并删除独立 WAN 接口**：进入「网络 → 接口」，删除 `wan` 和 `wan6` 接口。
4. **将 `wan` 物理口并入 `br-lan`**：进入「网络 → 接口 → 设备」，编辑 `br-lan`，在「网桥端口」中勾选/添加 `wan`（最终包含 `lan2`、`lan3`、`lan4`、`wan`），点击保存。
5. **修改管理 IP 为主路由同网段**：进入「网络 → 接口」，编辑 `lan`：
   - **静态管理 IP（推荐）**：将 IPv4 地址改为主路由同网段未占用地址（例如主路由是 `192.168.3.1`，则填 `192.168.3.4/24`），IPv4 网关与自定义 DNS 均填主路由 IP（如 `192.168.3.1`）；
   - **或改为 DHCP 客户端**：若希望由主路由自动分配管理 IP，也可直接将 `lan` 协议切换为 `DHCP 客户端`。
   - 点击「保存并应用」（若弹出回滚倒计时且已切换网段，请选择「强制应用」）。
6. **修改 Wi-Fi 名称与密码**：进入「网络 → 无线」，按需修改 2.4G / 5G / 6G 的 SSID 与无线密码（**建议保持 6 GHz `radio2` 的 TX Beamformer 关闭状态**，避免过夜 EHT Sounding 锁速）。
7. **接入主路由**：将电脑网卡改回「自动获取 IP (DHCP)」，用网线将 XR1710G 任意 10GbE 网口（原 `wan` 或 `lan2`）连到上级主路由/交换机，之后直接通过新管理 IP（如 `http://192.168.3.4`）访问即可。

**方式 B：通过 SSH 一键配置（以主路由 `192.168.3.1`、AP 管理地址 `192.168.3.4/24` 为例）**
```sh
# 1. 电脑手动配 192.168.50.10/24 后登录：ssh root@192.168.50.1（空密码）
passwd  # 修改 root 密码

# 2. 四口全桥接 + 删除独立 wan/wan6 + 设为主路由同网段静态管理 IP
uci -q del_list network.@device[0].ports='wan'
uci add_list network.@device[0].ports='wan'
uci -q delete network.wan
uci -q delete network.wan6
uci set network.lan.proto='static'
uci -q delete network.lan.ipaddr
uci add_list network.lan.ipaddr='192.168.3.4/24'
uci -q delete network.lan.netmask
uci set network.lan.gateway='192.168.3.1'
uci -q delete network.lan.dns
uci add_list network.lan.dns='192.168.3.1'
uci commit network
/etc/init.d/network restart
```
> 若希望 `br-lan` 由上级主路由 DHCP 自动分配管理 IP，把上面 `network.lan` 相关几行替换为：`uci set network.lan.proto='dhcp' && uci -q delete network.lan.ipaddr && uci -q delete network.lan.netmask && uci -q delete network.lan.gateway && uci -q delete network.lan.dns`。
>
> **Phase J v3 开箱自动优化说明**：本镜像已将 `npu_tx_band_map=2`、四核 GICv3 IRQ 分核（`/etc/rc.local`）、5 GHz `radio1`（信道 `44`、`txpower=30`、全关 TX `VHT/HE/EHT BF`、`background_radar=0`）以及 6 GHz `radio2` 默认关闭 `eBF` 全部内置，刷完即可冷启动生效，无需再手动执行 Phase G 调优命令。

#### 3. 分区兼容性与跨版本刷机

本固件、同系列 `gemtek,xr1710g` 标准版、`YYH` (`gemtek,xr1710g-ubi`) 与 `xmiqz` LEDE 均使用**完全一致的 SPI-NAND UBI 2.0 分区布局**（`ubi` 起始 `0x00700000`、大小 `0x1b700000` / 439 MiB）。

- **从同系列（`gemtek,xr1710g`）升级**：直接在 LuCI 或 SSH 执行 `sysupgrade -v <itb>`（建议仅保留 `network` / `wireless` / `system` / `dropbear` / `shadow` 等纯 AP 配置；若旧 `/etc/rc.local` 未改动，升级后会自动刷新为新版内置脚本）。
- **从 YYH（`gemtek,xr1710g-ubi`）或 LEDE 刷入本固件**：因 `board_name` 字符串与原分支配置结构不同，请通过 SSH 上传 `.itb` 到 `/tmp/` 后使用 `-F -n`（不保留原路由配置，防止带入冲突项）：
  ```sh
  sysupgrade -F -v -n /tmp/immortalwrt-nijigencg-20261126-pure-ap-phasej-v2-airoha-an7581-gemtek_xr1710g-squashfs-sysupgrade.itb
  ```
  刷机重启完成后，按上方「第 1、2 节」手动设 `192.168.50.x/24` 静态 IP 接入 `http://192.168.50.1` 完成首次配置即可。

---

### 自行编译与门禁验证

> **重要文件系统警告**：严禁在带私有 ACL 掩码的 NAS 目录（如强制文件为 `0700` 的 Btrfs `trimacl` 挂载点）直接编译固件，否则 `root.squashfs` 中 `/sbin/ubusd`、`/lib/libc.so` 与非 root 守护进程会因权限缺失导致无法启动。请务必在**标准 POSIX 权限文件系统**（如原生 `ext4` 或 `ext4` 回环镜像）中克隆并构建。

```bash
# 1. 更新并安装 feeds
./scripts/feeds update -a
./scripts/feeds install -a
FEED_PATCHES_STRICT=1 bash scripts/select-feed-providers.sh
FEED_PATCHES_STRICT=1 bash scripts/apply-feed-patches.sh

# 2. 使用纯 AP 配置
cp 1710-ap-only.config .config
make defconfig

# 若构建机已安装 clang/llvm >= 15，可改用宿主 BPF 工具链加速构建：
# scripts/config --enable BPF_TOOLCHAIN_HOST --set-str BPF_TOOLCHAIN_HOST_PATH /path/to/llvm15 --enable USE_LLVM_HOST --disable BPF_TOOLCHAIN_BUILD_LLVM --disable USE_LLVM_BUILD
# make defconfig

# 3. 下载源码并编译
make download -j$(nproc)
make -j$(nproc) world
```

**刷机前必检门禁**：使用 `unsquashfs4 -ll` 确认 `.itb` 内 `rootfs-1` 系统目录及二进制权限为标准 POSIX（`0755`/`0644`，无 `0700`），建议通过 QEMU `aarch64` 冷启冒烟测试及 `sysupgrade -T` 校验后再刷入真机。

---

### 鸣谢

- [ImmortalWrt](https://github.com/immortalwrt/immortalwrt) 与 [OpenWrt](https://openwrt.org/) 社区

---

<a id="english"></a>
## English

### Overview

This project independently maintains **ImmortalWrt Pure-AP Wi-Fi 7 firmware** for the **Gemtek XR1710G**, focusing on high-throughput wired and wireless Layer 2 bridging with low CPU usage. The device combines an Airoha AN7581 quad-core A53, MediaTek MT7996 tri-band Wi-Fi 7 and dual 10GbE RTL8261BE. This repository provides firmware releases, source, configuration, benchmarks and flashing instructions.

The project builds on a Linux `6.18.60` baseline (commit `475b6b67ca`), maintaining Pure-AP configuration, hardware offload, wireless driver fixes and stability improvements.

Prebuilt firmware & checksums are published under [Releases](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases):
- **Latest Dual-Slot A/B Signed Bundle (Recommended, requires [`XR1710G-AB-Uboot v1.0.0`](https://github.com/nijigenCG/XR1710G-AB-Uboot/releases/tag/v1.0.0))**: [`xr1710g-pure-ap-ab-20261222-52803aed`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-ab-20261222-52803aed) (`.tar` `SHA256: 277b43392b8b5d824a7e08d0b0ae646c9c7cdfe84807e117850c2b83eba6e6d1`).
- **Latest Single-Slot `sysupgrade` Image (Stock single-slot U-Boot, with `fwtool` metadata)**: [`xr1710g-pure-ap-20261222-52803aed`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-20261222-52803aed) (`.itb` `SHA256: b4fd7eab320baaf64f448dbd0a01ea530691822774a9548f941f2c85226a07b9`).

- **Kept for maximum L2 AP bridge performance**:
  - Airoha **NPU (`0.1111`)** + **PPE / PPE2 / L2B** hardware offload with **`bridger`** eBPF bridge acceleration (`cls_bpf`, `cls_flower`, `act_vlan`).
  - Tri-band MT7996 Wi-Fi 7 (`2.4G / 5G 160 MHz / 6G 320 MHz EHT`, `wpad-mesh-mbedtls`, `luci-app-mlo`) with full `30 dBm` 6 GHz TX power, runtime **`npu_tx_band_map`** (`0=stock`, `1=6G->PCIe0`, `2=5G+6G->PCIe0` Gen3 x2 `15.752 Gb/s`), and Phase G EHT320 BF/HE/RC fixes.
  - Lightweight UI & hardware utilities (`luci-base` + Bootstrap, `uhttpd` HTTP `:80`, `dropbear` SSH `:22`, minimal `firewall4`, Airoha fan/NPU/recovery LuCI apps) plus `iperf3`, `ethtool-full`, `iw`, `tcpdump`, and `i2c-tools`.
- **Permanently removed**: `ppp*`, `dnsmasq*`, `odhcpd*`, `kmod-nft-fullcone`, `luci-app-firewall`, `kmod-nf-nathelper`, `luci-theme-argon`, `ruby`, and all VPN/proxy/DDNS/UPnP router bloat.

### Iteration Roadmap & Phase-by-Phase Summary

Every driver or platform change is isolated, trial-booted on the spare A/B slot, hardware-verified via A/B/A testing, and merged only when it proves measurable gains or zero-regression root-cause fixes (rejected or falsified candidates—such as `P01a/b`, `N01a`, `W02`, `H01a`, and `L01-diag` HW-RRO `flush_timeout=128/32/8`—are kept out of `master`).

| Stage / Commit | Core Optimizations & Root-Cause Fixes | Hardware-Verified Gains (OnePlus 13 ↔ 10GbE `fnOS`) | Report |
| :--- | :--- | :--- | :--- |
| **Phase B v2 → Phase G** | Keep Airoha NPU/PPE + `bridger` eBPF L2 offload; add `npu_tx_band_map=2` (5G+6G → PCIe0 Gen3 x2 `15.75 Gbps`); fix EHT320 BF/HE/RC; isolate 6G eBF MCS 7 stall | 6 GHz DL jumps from `1.1–1.5 Gbps` (87%–94% CPU without `bridger`) to **`2.78–3.05 Gbps`** (`~1%` CPU), UL **`2.25 Gbps`** | [BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md) |
| **Phase J v2 / v3** | Bake `npu_tx_band_map=2`, 4-core IRQ split, 5G ch `44` & default 5G/6G TX BF off; unpack `128/129/132/134` + 24 upstream `mt76` fixes; zero-error `procd` WDT; RTL8261BE `ethtool -S` | 6 GHz P1 **`3092 Mbps`** (0 retx), P16 **`3497 Mbps`** (1s peak `3649`), zero boot `dmesg` errors; eliminates overnight MCS 2/7 Sounding stalls | [BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md) |
| **MU Mitigation + 6G Discovery** (`35267a92` / `588609d`) | Default `dl_ofdma=0` on NPU Pure-AP builds; enable firmware-offloaded 6 GHz `unsol_bcast_probe_resp_interval=20` TU | Prevents persistent 5 GHz MCS 2 collapse after multi-client small-packet bursts; faster passive 6 GHz SSID discovery | [XR1710G-MU-SLOWDOWN.md](docs/XR1710G-MU-SLOWDOWN.md) |
| **`7c3da86a`** | `MT_RXQ_NPU1` `defer_hard_irqs=1` + `gro_flush_timeout=20µs`; WTBL wrap guard; `tx_retries`/`tx_failed` fix; coalesce tri-band `ALL_STA_INFO` polls; 6G FILS/UBPR tag fix | AP-local UL `NPU1` IRQs **`-99.94%`**, avg AP CPU **`-40.5%`**; `mt7996e` polling IRQs **`-30% to -40%`** | [`7c3da86a`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/commit/7c3da86a) |
| **`7868b954`** | Kernel `9999-41` (`NPU_IRQ_RX_MASK(q)` fix preventing cross-queue W1C IRQ clearing) + zero-overhead `ba_state` / `txs_samples` / `RC-SMPS` diagnostics | Same-position `A1→B1→A2`: 6G DL median **`+215 to +298 Mbps`** (`3037 Mbps`, 0 dips/90s), 5G DL **`+257 to +362 Mbps`** (`1540 Mbps`), `NPU0` IRQs **`-31% to -43%`** | [XR1710G-NPU-RX-IRQ-BENCHMARK.md](docs/XR1710G-NPU-RX-IRQ-BENCHMARK.md) |
| **`3c7eba3a`** (**M1 + M6**) | `packet-steering.sh` co-locates `napi/phy0-0` `idx=8/9` with `mt76-npu.0/1` IRQs on `CPU2/CPU3`; upstream `9999j/k/l` fix A-MPDU base `0xa24`, 64-bit PER, device-wide A-MSDU | Equal-weighted `B1→A→B2`: 6G DL **`IPI1` -90.3%** (`81,110.5 → 7,870.7`), UL **`IPI1` -61.1%** (`24,372.5 → 9,492`), net 4-core DL CPU **`-11.8%`** (`19.23% → 16.97%`, `CPU3 13.18%→1.27%` migrating to `CPU2 4.02%→13.70%`), flat throughput (`-0.31% / +0.57%`); restores 16-bucket aggregation (`200+` 46%–68%) and chip-wide A-MSDU telemetry | [XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md](docs/XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md) |
| **`8bb54d61`** (**M2**) | `9999m`–`9999p`: defer NPU NAPI schedule until rebind, fail-closed NPU stop check, L1 SER abort/escalate to full reset, hold `wiphy_lock` across L1 SER | Zero datapath overhead; Slot B DL `2939.2 Mbps` (`200+` 67.6%); concurrent `TOS 0xb8` ping under `2.6–3.2 Gbps` DL: 50/50 0% loss, med **`5.59 ms` / p95 `10.44 ms`** (controlled fault-injection recovery test pending) | [XR1710G-RESET-RECOVERY-HARDENING.md](docs/XR1710G-RESET-RECOVERY-HARDENING.md) |
| **`ce0bee53`** (Slot A Standby Baseline) | 8 surgical upstream `openwrt/mt76` fixes (`9999q`–`9999x`: thermal `throttle1`, survey step clamp, WA QoS map sync, dual-size `ADM_STAT`, preserve `vow_atf`, WA `0x7e0` guard, post-install `hw_key_idx`, BF slot release) | `checkpatch` 0 errors/0 warnings; Slot A **overnight soak `22h 26m+`** (`AER=0/0`, zero runtime drops/warnings; occasional boot-time `mt7996_mac_tx_free+0x76c` `WARN_ON_ONCE` audited in `T02` as benign upstream 64B bring-up event). C01 10s DL P8 `3661.9` / UL `2221.3 Mbps`; 2026-12-21 fixed-position 30s baseline DL P4 **`2934–2949`** / P8 **`3048–3100 Mbps`** | [XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md) |
| **`387653bd`** (Slot B Standby Baseline) | **`C02` Batch 1 (4 zero-hot-path upstream fixes, `9999y`–`9999zb`, `PKG_RELEASE=13`)**: thermal sysfs mutex, probe-fail hardware teardown, NPU RX init-fail DMA/NAPI cleanup, first-fragment Ethernet header length guard + **`scripts/check-firmware-artifacts.sh` CI rootfs gate** (`0755 0/0` + XZ zero-BCJ) | `checkpatch` 0 errors/0 warnings; `mt76.ko` `.text` unchanged; Slot B prod confirm: DL P8 **`3333.5`** / UL P8 **`2859.9 Mbps`** (`0xb8` 0% loss, 3-radio thermal write-back OK, `AER=0/0`, zero warnings on that boot); **Slot B `387653bd` exploratory `W05` 600s soak** (`ph -40 / AP -52 dBm`, pre-checks `2946–2972 Mbps` < 3000 gate): **`2952.34 Mbps`** (`206.22 GiB`, `65.9 retx/GiB`, first→last min `-0.97%`, `0/600` seconds `<2500 Mbps`, Band 2 `HW PER 1.19%`, `200+ 77.8%`, chip-wide `7-MSDU 99.0%`, `0xb8 200/200` 0% loss, `phy0.2 58→65°C` `throt=0`) | [XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md) |
| **`52803aed`** (**Current Prod Baseline, Slot A Confirmed**) | **`C02b + C02c` (4 upstream dup-WTBL & peer NSS/LDPC fixes, `9999zc`–`9999zf`, `PKG_RELEASE=14`)**: set dup WTBL range via `MT7996_WTBL_SIZE` after reset, keep station WCIDs out of dup WTBL, clamp HE/EHT MCS maps to peer `rx_nss`, mask LDPC bits in STA rec TLVs (`2ca4d4280c` deferred) | `checkpatch` 0 errors/0 warnings; `mt76.ko` & `mt76-connac-lib.ko` `.text` byte-identical; isolated Slot A trials (`C02b` DL `2905.7` / UL `2452.5`; `C02c` stationary DL `3300.6` `0xb8 39/40` `2.5%` loss `max 51.6 ms` / UL `2291.4` `30/30`); Slot A 10s confirm (`3020.94 / 2403.95 Mbps`, round 6; 5621 retx later traced via `logcat` to 10s lockscreen `screen_toggled:0` RTO); **2026-12-23 `9h 03m` overnight zero-drop + zero-screen-event retest**: `DL P8` 3×30s **`2897.1 / 2925.2 / 2979.6 Mbps`** (`64.5–80.9 retx/GiB`, `0xb8 120/120` 0% loss) & **Slot A exploratory 600s soak** `2719.71 Mbps` (`189.97 GiB`, `87.5 retx/GiB`, `0xb8 300/300` 0% loss, `0x00 p95 229–231 ms`, min 7–8 `NSS 1` dip self-recovered to `2965/2913 Mbps`, `AER=0/0`, zero warnings on current boot); Slot B clean `387653bd` standby (tri-band TX power `28/30/30 dBm`) | [XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md) |

**Roadmap Status**: **Phase 1** (`M1` telemetry + native NTP 90% · `M2` reset/recovery hardening 🔄 60%, all 8 `C02` safety fixes `9999y`–`9999zf` landed; cross-version boot `T02` `TX_FREE` warning remains open P0, controlled fault-injection pending) → **Phase 2** (`M3` A-MPDU/BA 🔄 80%, Slot B `2952.3` & Slot A `2719.7 Mbps` exploratory 600s soaks done, `L01-diag` falsified · `M4` RA/MCS/BF 🔄 45%, position-sensitivity observed, same-firmware round-trip distance & safe BF recovery pending · `M5` VoW/QoS & non-PPE latency 🔄 70%, `9999b` retained, 200 ms non-PPE tail unresolved & non-Qualcomm client check pending) → **Phase 3** (`M6` NPU/PPE/WDMA 80% · `M7` PCIe/QDMA/memory 50% · `M8` firmware audit 65%, `0.1111` Core 3/4/5/6 disassembled; `2026-01-30` NPU & `20260721` WM latest) → **Phase 4** (`M9` RF/thermal, Win11 `Q02` 5 GHz matrix when awake & non-Qualcomm Wi-Fi 7 client 45% · `M10` dual-slot soak & rolling releases 65%, Slot A `52803aed` confirmed prod `9h+` clean overnight, Slot B clean `387653bd` standby, CI `0755`+zero-BCJ gate live).

### Comparative Benchmark Summary (OnePlus 13 6 GHz `320 MHz` ↔ 10GbE `fnOS`)

See the full analysis, Phase G PCIe0 & 6 GHz eBF A/B experiments, and server tuning notes in [docs/BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md).

| Firmware | Kernel | `bridger` L2 Offload | 6 GHz Power / Key Tuning | `ppe_bnd` Entries | AP CPU (`cpu0` / Peak) | DL `P1` / `P4` / `P16` (Mbps) | UL `P1` / `P4` / `P16` (Mbps) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **Pure-AP (`Phase J v2`)** | `6.18.60` | **Enabled** | **`30.00 dBm`** / `map=2`, **4-core IRQ**, **6G `eBF=0` built-in** | **`4 ~ 34`** | **`~1%`** (zero `dmesg` errors) | **`3092`** (`CUBIC`) / **`3193`** (`P8:` **`3448`**) / **`3497`** (`1s:` **`3649`**) | — / **`3124`** / **`3312`** (`P8`, `1s:` **`3622`**) |
| **Pure-AP (`Phase G`)** | `6.18.60` | **Enabled** | **`30.00 dBm`** / `npu_tx_band_map=2`, `radio2 eBF=0` | **`4 ~ 34`** | **`~1%`** | `1890` / **`2780~3050`** / **`2819~3050`** | — / **`2245`** (`MCS 10`) / — |
| **Pure-AP (`Phase B v2`)** | `6.18.60` | **Enabled** | `30.00 dBm` / `-42 dBm` | `4 ~ 34` | `0.46% ~ 1.62%` (`12.5%`) | `1793` / `2364~2453` / `2633~2713` | `1594` / `1808~1848` / `1890~1914` |
| **YYH (`xr1710g_260831`)** | `6.18.44` | Missing | `30.00 dBm` | `0` | `86.7% ~ 94.0%` | `42` / `1400` / `1457` | `793` / `775` / `793` |
| **`xmiqz` LEDE (`R26.11.6`)** | `6.18.60` | Missing | Locked to **`12.00 dBm`** / `-58 dBm` | `0` | `74.4% ~ 94.2%` | `44` / `1066` / `924` (`1145`) | `792` / `808` / `799` |

### Key Source Changes over Upstream `475b6b67ca`

#### Pure-AP startup and wireless forwarding (partially tested)

- **MT7996 upstream Batch 3 dup-WTBL & peer NSS/LDPC hardening (`9999zc`–`9999zf`, Slot A confirmed in production)**. `mt76` (`PKG_RELEASE=14`) backports four individually Slot A–tested upstream `openwrt/mt76` fixes: `9999zc` (`2640e666bd`, set duplicate WTBL range using `MT7996_WTBL_SIZE` after reset), `9999zd` (`7b0f303b12`, keep station WCIDs out of the duplicate WTBL range while preserving PPE binding), `9999ze` (`dd70a38d1f`, limit HE/EHT MCS maps to peer `rx_nss`), and `9999zf` (`4fe0a8453c`, mask LDPC bits in `mt7996_mcu_sta_{ht,vht,he}_tlv` while keeping `he_ldpc` active across all three bands). Upstream `2ca4d4280c` (`tx.c` hot-path `WARN_ON_ONCE`) is deferred (`mt76.ko` and `mt76-connac-lib.ko` `.text` byte-identical). Following 10s bidirectional Slot A confirmation (`3020.94 / 2403.95 Mbps`) and `9h 03m` overnight zero-drop stability, 2026-12-23 zero-screen-event retesting verified `DL P8` 3×30s `2897.1 / 2925.2 / 2979.6 Mbps` (`64.5–80.9 retx/GiB`, `0xb8 120/120` 0% loss) and an exploratory 600s Slot A soak at `2719.71 Mbps` (`189.97 GiB`, `87.5 retx/GiB`, `0xb8 300/300` 0% loss, `0x00 p95 229–231 ms`, `AER=0/0`, zero warnings on current boot; tri-band TX power remains `28/30/30 dBm`; controlled reset recovery and OMN tests remain pending). Slot B stays untouched as clean `387653bd`. See [docs/XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md).
- **MT7996 upstream Batch 2 safety hardening (`9999y`–`9999zb`) & CI rootfs gate (Slot B hardware-verified & confirmed in production)**. `mt76` (`PKG_RELEASE=13`) backports four zero-hot-path upstream `openwrt/mt76` fixes: `9999y` (`6e50dcb862`, hold `dev->mt76.mutex` across `mt7996_mcu_set_thermal_protect()` in `hwmon` store), `9999z` (`53797392c9`, stop hardware and reclaim NAPI/MCU/tokens/DMA/RRO on probe failure, adapted to local patch `132` bitfield `hw_init_done`), `9999za` (`c876420450`, init TX NAPI before NPU RX queues and clean up DMA/RX NAPIs on NPU RX queue init failure), and `9999zb` (`025dd5b2d9`, check `skb_headlen` in `mt76_connac2_reverse_frag0_hdr_trans()` before `skb_pull`/`skb_push`). `scripts/check-firmware-artifacts.sh` now enforces SquashFS XZ zero-BCJ streams and `root='/' drwxr-xr-x 0/0` on every `.itb`. Production Slot B confirmation verified `3333.5 Mbps` DL / `2859.9 Mbps` UL, `0%` `0xb8` ping loss, 3-radio thermal write-back OK, `AER = 0/0`, and zero `dmesg` warnings, keeping Slot A untouched as clean `ce0bee53`. See [docs/XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md).
- **MT7996 / NPU reset and recovery path hardening (Slot B hardware-verified, zero regression)**. `mt76` (`PKG_RELEASE=11`) adds four recovery-path hardening patches: `9999m` (defer NPU RX NAPI polling during full reset until `__mt7996_npu_hw_init()` succeeds), `9999n` (require confirmed `__mt7996_npu_hw_stop()` before reclaiming TX tokens/DMA rings and fail closed on retry exhaustion), `9999o` (adapted from upstream `0508c864`: abort stalled L1 SER handshakes/NPU re-init failures cleanly, balance NAPI/worker, and escalate to full reset without racing `dump_work`), and `9999p` (adapted from upstream `e246c9cd25`: hold `wiphy_lock(hw->wiphy)` ahead of `dev->mt76.mutex` across L1 SER recovery and unlock symmetrically on abort/restart). Live Slot B 6 GHz 320 MHz testing verified `2886.7 / 2939.2 Mbps` DL (`200+` aggr `67.6%`, `PER 1.76%–1.82%`, `VO ping p95 17.67 ms`, `IPI1 6.4k–8.1k`), `AER = 0/0`, and zero `dmesg` warnings. See [docs/XR1710G-RESET-RECOVERY-HARDENING.md](docs/XR1710G-RESET-RECOVERY-HARDENING.md).
- **MT7996 upstream control-path, thermal, and reliability hardening (Slot A hardware-verified + 22h+ overnight soak)**. `mt76` (`PKG_RELEASE=12`) backports eight zero-hot-path upstream `openwrt/mt76` fixes: `9999q` (thermal duty unsolicited event so `hwmon throttle1` reflects actual throttling), `9999r` (clamp negative 32-bit TX time survey steps), `9999s` (wait for WA `SET_QOS_MAP` answer across L1 SER), `9999t` (handle both `ADM_STAT` entry sizes), `9999u` (preserve `vow_atf` across full reset), `9999v` (guard WA `0x7e0` command length limit), `9999w` (store `hw_key_idx` only after successful `SET_KEY`), and `9999x` (release BF sounding slots on STA disassociation and bandwidth resend). C01 10s candidate runs hit `3469.6 / 3631.7 / 3661.9 Mbps` DL (peak `3693.1 Mbps`, `0xb8` ping 35/35 0% loss, med `9.92` / p95 `16.36 ms`) and `2221.3 Mbps` UL; prod promotion 10s runs measured `2036.9` (`PER 7.08%`, `0xb8` ping 34/35 = 2.9% loss) / `3126.0` DL and `1999.8 Mbps` UL; 2026-12-21 fixed-position 30s baseline (5 scan-free runs) sustained `2934–2949` (P4) / `3048–3100 Mbps` (P8) with `22h 26m+` overnight soak, `AER = 0/0`, and zero runtime `dmesg` warnings (an occasional boot-time `mt7996_mac_tx_free+0x76c` `WARN_ON_ONCE` ~48s after 2.4G forwarding was audited in `T02` as a benign upstream 64B MT7996 bring-up event with clean `PLE`/`AQL`). See [docs/XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md).
- **NPU threaded-NAPI CPU affinity alignment and MT7996 TX stats fixes (A/B/A hardware-verified)**. `airoha-an7581-mt7996-board` (`PKG_RELEASE=4`) updates `packet-steering.sh` to sort `napi/phy*` workers numerically and co-locate `MT_RXQ_NPU0/1` (`idx=8/9` of 16) with their `mt76-npu.0/1` hard IRQs on `CPU2` / `CPU3` (falling back safely to round-robin if topology differs), cutting equal-weighted `B1 → A → B2` 6 GHz 10GbE `IPI1` wakeups by **90.3%** on DL (`81,110.5 → 7,870.7`) and **61.1%** on UL (`24,372.5 → 9,492`), reducing net 4-core DL AP CPU by **11.8%** (`19.23% → 16.97%`, with `CPU3 13.18%→1.27%` migrating to `CPU2 4.02%→13.70%`), and keeping throughput flat (`-0.31% / +0.57%`). `mt76` (`PKG_RELEASE=10`) backports three upstream MT7996 telemetry fixes: `9999j` (`6ffd8c22`, fix `MT_TX_AGG_CNT` base to `MIB_TRDR0` and print all 16 debugfs buckets), `9999k` (`c461841f`, widen TX MPDU/A-MSDU MIB counters to 64-bit and fix PER), and `9999l` (`6df73b95`, track clear-on-read PLE A-MSDU counters per device). See [docs/XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md](docs/XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md).
- **Airoha NPU RX IRQ mask fix and zero-overhead MT7996 diagnostics (A/B/A hardware-verified)**. Adds kernel patch `target/linux/airoha/patches-6.18/9999-41-net-airoha-npu-acknowledge-only-requested-wlan-rx-irq.patch` and three zero-datapath-overhead `mt76` (`PKG_RELEASE=9`) diagnostic patches (`9999g`/`9999h`/`9999i`); see [docs/XR1710G-NPU-RX-IRQ-BENCHMARK.md](docs/XR1710G-NPU-RX-IRQ-BENCHMARK.md).
- **MT7996 / NPU RX, polling, and telemetry fixes (hardware-verified)**. `mt76` (`PKG_RELEASE=8`) adds five individually hardware-tested patches: (1) enable NAPI `defer_hard_irqs=1` and `gro_flush_timeout=20000 ns` on MT7996 `MT_RXQ_NPU1` (-99.94% AP-local UL NPU1 IRQs, -40.5% avg AP CPU); (2) re-select the WTBL window and re-read on backwards airtime deltas to eliminate false 32-bit wraparound jumps; (3) stop counting successful `tx_retries` as `tx_failed`; (4) coalesce redundant tri-band device-wide `ALL_STA_INFO` MCU polls to ~500 ms (-30% to -40% `mt7996e` IRQs); (5) derive 6 GHz in-band discovery `tx_type` from the template actually built when FILS/UBPR change flags arrive together.
- **6 GHz unsolicited broadcast Probe Response (`unsol_bcast_probe_resp_interval=20`)**. `wifi-scripts` adds the `unsol_bcast_probe_resp_interval` (`0..20` TUs) UCI option and defaults it to `20` TUs on visible transmitting 6 GHz AP BSSes when the driver advertises `NL80211_EXT_FEATURE_UNSOL_BCAST_PROBE_RESP` (firmware-offloaded on MT7996, with the RNR active bit set on co-located bands) to speed up 6 GHz passive discovery. Hidden SSIDs, non-transmitted MBSSID BSSes, and raw `fils_discovery_max_interval` overrides are respected without conflict; set `unsol_bcast_probe_resp_interval='0'` in UCI to disable.
- **Persistent 5 GHz slowdown**. XR1710G Pure-AP builds with NPU support load `mt7996e` with `dl_ofdma=0`. This avoids a reproduced MCS 2 slowdown after concurrent small-packet downloads. It disables downlink OFDMA on all three bands and may reduce scheduling efficiency in dense deployments. Uplink OFDMA, channel widths and transmit power are unchanged. See the [test results and rollback](docs/XR1710G-MU-SLOWDOWN.md).

- Pure-AP loads `mt7996e` with `npu_tx_band_map=2` so 5 GHz and 6 GHz use PCIe0 before `bridger` starts. The `rc.local` fallback remains for older module settings.
- NPU RX delivers packets in batches per NAPI poll. Packets reaching the CPU use a 32-bit hash for RPS while the PPE keeps the original flow index. Fully offloaded traffic bypasses this step.
- The driver notifies the NPU when a single-link station disconnects. The updated `bridger` removes stale forwarding rules. The `mt76` backports cover power-save polling, MLO link changes and 6 GHz discovery frames.
- If a Pure-AP upgrade restores `/etc/config/wireless`, the board defaults leave saved radio settings in place. Fresh installs still use 5 GHz channel 44, EHT160 and 30 dBm.

#### Earlier changes

1. **Kernel & `mt76` Build Fixes (`9999-16`, `126`, `9995`)**: Adds missing forward declaration for `airoha_ppe_flow_stats_available()` in `airoha_ppe_debugfs.c` and fixes patch `126`/`9995` hunk formatting.
2. **Pure-AP Dependency Decoupling (`1710-ap-only.config`)**: Switches `default-settings` to `+luci-base`, removes `kmod-nft-fullcone` from `firewall4`, disables broken `argon` footer patch, and enables `iperf3`.
3. **MT7996 Phase B Controls & EHT320 Fixes (`9996`, `9997`)**: Adds live debugfs switches `sku_power_ctrl` / `bf_backoff_ctrl`, fixes `mt7996_mcu_sta_bfer_eht()` 320 MHz sounding dim shift (`<< 2`), and raises `max_amsdu_num` from `8` to `31`.
4. **MT7996 Phase G PCIe0 NPU Map & EHT320 BF/HE/RC Fixes (`9998`, `9999`)**: Adds runtime `npu_tx_band_map` (`0=stock`, `1=6G->PCIe0`, `2=5G+6G->PCIe0` Gen3 x2 `15.752 Gb/s`), fixes `mt7996_mcu_sta_bfer_eht()` BW320→BW160 fallthrough + clamping + `ng16`/`codebook`, adds `BW320` case in `mt7996_mcu_sta_he_tlv()`, syncs `STA_REC_BF` in `mt7996_mcu_add_rate_ctrl()`, and logs concise `STA_REC_BF` diagnostics.

### Flashing & Pure-AP Setup Guide

#### 1. Fresh Install Defaults (`sysupgrade -n` / Clean Flash)

| Item | Default Value | Notes |
| :--- | :--- | :--- |
| **Management Address** | `http://192.168.50.1` | Static `192.168.50.1/24` (netmask `255.255.255.0`), hostname `XR1710G`, SSH `:22` |
| **Username / Password** | `root` / *(empty)* | Blank password works for both LuCI and SSH on first boot; set a password immediately |
| **Default Port Layout** | LAN: `lan2`, `lan3`, `lan4` (`br-lan`)<br>WAN: `wan` (DHCP client) | Firewall rejects WAN input by default; connect via `lan2`/`lan3`/`lan4` or default Wi-Fi first |
| **DHCP Server** | **Removed (`dnsmasq`/`odhcpd` omitted)** | Clients will **not** receive an IP automatically on first boot; set a static IP (`192.168.50.x/24`) on your PC/phone |
| **Default Wi-Fi (Country `US`)** | 2.4 GHz: **`ImmortalWrt-2G`** (`WPA2-PSK`, `HE20`, auto ch, `28 dBm`)<br>5 GHz: **`ImmortalWrt-5G`** (`WPA2/WPA3`, `EHT160`, ch `44`, `30 dBm`, TX `VHT/HE/EHT BF=0`)<br>6 GHz: **`ImmortalWrt-6G`** (`WPA3-SAE`, `EHT320`, ch `37`, `30 dBm`, TX `eBF=0`) | **Default Wi-Fi password for all 3 bands: `12345678`**; change SSIDs and passphrases after login |

> **First-Boot Connection Tip**: Because `dnsmasq` and `odhcpd` are removed by design, assign a static IP such as `192.168.50.10` / `255.255.255.0` on your PC or phone, connect to `lan2`/`lan3`/`lan4` (or one of the default Wi-Fi networks above), and open `http://192.168.50.1` or `ssh root@192.168.50.1`.

#### 2. Configuring as a 4-Port L2 Pure AP

1. **Set a root password** (`System → Administration` in LuCI or `passwd` over SSH).
2. **Bridge all 4 Ethernet ports (`lan2`, `lan3`, `lan4`, `wan`) into `br-lan`** and remove the standalone `wan`/`wan6` interfaces so both 10GbE ports and both 1GbE ports act as a single L2 switch/AP bridge.
3. **Move `lan` onto your main router's subnet** (static IP + gateway + DNS pointing to your main router, or `proto='dhcp'`), then update your Wi-Fi SSIDs and passwords (keep 6 GHz `radio2` TX Beamformer disabled to avoid overnight EHT Sounding stalls).

Example SSH one-shot setup (main router `192.168.3.1`, AP management IP `192.168.3.4/24`):
```sh
passwd
uci -q del_list network.@device[0].ports='wan'
uci add_list network.@device[0].ports='wan'
uci -q delete network.wan
uci -q delete network.wan6
uci set network.lan.proto='static'
uci -q delete network.lan.ipaddr
uci add_list network.lan.ipaddr='192.168.3.4/24'
uci -q delete network.lan.netmask
uci set network.lan.gateway='192.168.3.1'
uci -q delete network.lan.dns
uci add_list network.lan.dns='192.168.3.1'
uci commit network
/etc/init.d/network restart
```
Then revert your PC back to DHCP and plug either 10GbE port (`wan` or `lan2`) into your upstream router/switch. In **Phase J v3**, `npu_tx_band_map=2`, 4-core GICv3 IRQ affinity (`/etc/rc.local`), 5 GHz `radio1` (`ch 44`, `30 dBm`, TX `VHT/HE/EHT BF=0`, `background_radar=0`), and 6 GHz `eBF=0` are baked in and activate automatically on cold boot.

#### 3. Partition Compatibility & Cross-Flashing

Standard `gemtek,xr1710g` builds, this Pure-AP baseline (`gemtek,xr1710g`), `YYH` (`gemtek,xr1710g-ubi`), and `xmiqz` LEDE share the identical SPI-NAND UBI 2.0 layout (`ubi` at `0x00700000`, size `0x1b700000`, 439 MiB). When switching across variants with a different `board_name`, flash cleanly with:

```sh
sysupgrade -F -v -n /tmp/immortalwrt-nijigencg-20261126-pure-ap-phasej-v2-airoha-an7581-gemtek_xr1710g-squashfs-sysupgrade.itb
```

After reboot, follow steps 1 and 2 above to connect via static IP `192.168.50.x/24` and complete Pure-AP onboarding.

### Build & Pre-Flash Verification

> **POSIX Filesystem Requirement**: Always build on a standard POSIX filesystem (native `ext4` or an `ext4` loopback image), never on ACL-clamped NAS mounts (`trimacl` forcing `0700`), or rootfs binaries (`ubusd`, `libc.so`, etc.) will fail on boot.

```bash
./scripts/feeds update -a
./scripts/feeds install -a
FEED_PATCHES_STRICT=1 bash scripts/select-feed-providers.sh
FEED_PATCHES_STRICT=1 bash scripts/apply-feed-patches.sh

cp 1710-ap-only.config .config
make defconfig
make download -j$(nproc)
make -j$(nproc) world
```

Verify `rootfs-1` permissions (`0755`/`0644`, zero `0700` dirs) via `unsquashfs4 -ll`, boot-test userspace in QEMU `aarch64`, and validate `/sbin/sysupgrade -T` before flashing.

### Credits

- [ImmortalWrt](https://github.com/immortalwrt/immortalwrt) & [OpenWrt](https://openwrt.org/)
