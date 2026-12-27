# ImmortalWrt for Gemtek XR1710G — Pure-AP Wi-Fi 7

**简体中文** · [English →](README.en.md)

[![Build Status](https://img.shields.io/github/actions/workflow/status/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/build-firmware.yml?branch=master&label=Build)](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/actions/workflows/build-firmware.yml)
[![Kernel](https://img.shields.io/badge/kernel-6.18.60-blue)](https://www.kernel.org/)
![SoC](https://img.shields.io/badge/SoC-Airoha%20AN7581-orange)
[![License](https://img.shields.io/badge/license-GPL--2.0-green)](https://spdx.org/licenses/GPL-2.0-only.html)

面向 **Gemtek / Brightspeed XR1710G**（Airoha AN7581 四核 A53 + MediaTek MT7996 三频 Wi-Fi 7 + 双 10GbE RTL8261BE）维护的 **ImmortalWrt Pure-AP 纯二层桥接固件**（Linux `6.18.60`，配置 `1710-ap-only.config`）。

**设计原则**：专注极致稳定、低 CPU 占用的有线 ↔ 无线二层高速桥接，把拨号、DHCP、路由与代理留给上级主路由：
- **完整保留硬件转发与 Wi-Fi 7 引擎**：Airoha NPU (`0.1111`) + PPE / L2B + `bridger` eBPF 二层桥接卸载；MT7996 三频 Wi-Fi 7（2.4G / 5G `160 MHz` / 6G `320 MHz`，实机功率 `28 / 30 / 30 dBm`）；开机自动将 5G + 6G 的 NPU TX 流量映射至 PCIe0 Gen3 x2（`npu_tx_band_map=2`）并固定四核 IRQ / NPU NAPI 同核亲和；轻量 LuCI（Bootstrap）、SSH、Airoha 风扇/NPU 管理及 `iperf3` / `ethtool-full` / `iw` / `tcpdump`。
- **永久精简冗余路由组件**：移除 `dnsmasq*`、`odhcpd*`、`ppp*`、`kmod-nft-fullcone`、`luci-app-firewall`、`luci-theme-argon`、`ruby` 及所有 VPN / 代理 / DDNS / UPnP 插件，杜绝 DHCP 冲突与后台杂音。

---

## 最新固件下载（`20261227-749c083d`）

预编译固件与校验和均发布在 [Releases](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases)，**[下载前先核对分区与槽位](#flashing)**。两个包都不能从原厂系统直接安装。

| 适用引导 | 最新版本 | 说明与校验（SHA-256） |
| :--- | :--- | :--- |
| **已完成双槽 A/B 迁移**<br>配套引导  [`XR1710G-AB-Uboot v1.0.0`](https://github.com/nijigenCG/XR1710G-AB-Uboot/releases/tag/v1.0.0) | [`xr1710g-pure-ap-ab-20261227-749c083d`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-ab-20261227-749c083d) | Ed25519 签名双槽包（支持试运行 + 看门狗自动回滚）<br>`.tar`: `001fa30fd95737bd7fa4c6a4f143692787d2b5ba89ea9fc9c8454afe9662152a` |
| **兼容单槽 `gemtek,xr1710g`** | [`xr1710g-pure-ap-20261227-749c083d`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-20261227-749c083d) | 标准 `squashfs-sysupgrade.itb`（含 `fwtool` 元数据）<br>`.itb`: `c24b25e6c4988c35051441b48ea68e078d03aa9133c2474d8a818068f50fc90f` |

---

## 实测性能（`20261225-4280407a`）

测试链路：一加 13（`PJZ110`，Wi-Fi 7 2×2，`Dozing` 息屏零亮熄屏干扰）↔ XR1710G（Pure-AP Slot B）↔ `fnOS`（10 GbE，`iperf3 -O 2`，独立端口 `5211`）。DL / UL 为手机下载 / 上传，P4 / P8 为 4 / 8 条并行 TCP 流。20 轮有效样本的详细报告见 [XR1710G-20261226-4280407a-BENCHMARK.md](docs/XR1710G-20261226-4280407a-BENCHMARK.md)。

| 频段（带宽 / 功率） | 测试项 | 均值 (Mbps) | 1s 峰值 (Mbps) | 并发 `0xb8` (p50 / p95) | AP CPU 均值范围 / 单核峰值 | 硬件 PER |
| :--- | :--- | ---: | ---: | :--- | ---: | ---: |
| **6 GHz**（ch37 `320 MHz` / `30 dBm`） | **DL P4 / P8** (各 3×30s) | **3629.8 / 3639.0** | **3801.0** | `10.9–11.5 / 19.8–21.6 ms` | `5.0–5.2% / 18.1%` | `0.8–2.6%` |
| **6 GHz**（`Dozing` 息屏） | **UL P4 / P8** (各 2×30s) | **1619.0 / 1869.6** | **2435.0** | `6.4–7.3 / 12.1–12.2 ms` | `1.8–1.9% / 4.2%` | `0.9–2.4%` |
| **5 GHz**（ch44 `160 MHz` / `30 dBm`） | **DL P4 / P8** (各 3×30s) | **1393.2 / 1350.0** | **1537.4** | `12.0–12.5 / 25.6–26.9 ms` | `2.7–3.0% / 8.6%` | `3.0–3.9%` |
| **5 GHz**（`Dozing` 息屏） | **UL P4 / P8** (各 2×30s) | **1213.7 / 1288.9** | **1549.8** | `8.4–14.0 / 15.8–57.8 ms` | `1.8% / 3.7%` | `3.6–6.0%` |

- 20 轮有效样本内零重关联、`AER = 0/0`、`dmesg` 零告警，测后三频温度 `52 / 50 / 51°C`（`throt = 0`）。
- **`bridger` 与 PPE 的历史对照**：在同设备历史横向对比（[BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md)）中，缺少 `bridger` 二层卸载的社区路由固件在纯 AP 桥接下 `ppe_bind = 0`，`cpu0` 软中断打满（`87%–94%`），6 GHz 下行被压在 `1.1–1.5 Gbps`；本次 6 GHz 下行各轮均采到 PPE 绑定项，整机 CPU 均值约 `5%`。各版本还有其他差异，不能把全部差距归因于单个组件。

---

## 演进路线与各阶段提升

本项目坚持**单变量隔离 → 双槽 A/B 试启动 → 实机复测验证 → 仅合入有实测收益或零回归根因修复**的原则（未见收益或证伪的候选均不合入主干）。

| 阶段 / 里程碑 | 核心优化与修复 | 实测提升与成果 | 专题文档 |
| :--- | :--- | :--- | :--- |
| **Phase B → G** | 保留 NPU/PPE + `bridger` 二层卸载；新增 `npu_tx_band_map=2` 将 5G/6G 切至 PCIe0 Gen3 x2（`15.75 Gbps`）；修复 EHT320 BF/HE/RC 并定位 6G eBF 锁 MCS 7 | 6 GHz DL 从无卸载固件的 `1.1–1.5 Gbps`（CPU `~90%`）提升至 **`2.78–3.05 Gbps`**（CPU `~1%`） | [BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md) |
| **Phase J v2 / v3** | 开箱固化 `npu_tx_band_map=2`、四核 IRQ 分流、5G 信道 `44` 及 5G/6G 默认关 TX BF；解包修复 `128/129/132/134` 与 24 项上游 `mt76` 修复；`procd` 看门狗协调；RTL8261BE `ethtool -S` | 根除 5G/6G 过夜 Sounding 锁速；开机 `dmesg` 零报错；支持万兆 GDM 硬件计数 | [BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md) |
| **多客户端规避 + 6G 发现**（`35267a92` / `588609d`） | NPU 构建默认 `dl_ofdma=0` 规避多客户端小包后 5 GHz 持续锁 MCS 2；6 GHz 默认启用固件卸载主动广播探测响应（`20 TU`） | 消除 5 GHz 多机小包持续掉速；加快 Wi-Fi 6E/7 被动扫描发现 6 GHz 热点 | [XR1710G-MU-SLOWDOWN.md](docs/XR1710G-MU-SLOWDOWN.md) |
| **NPU 中断与同核亲和**（`7c3da86a` / `7868b954` / `3c7eba3a`） | `MT_RXQ_NPU1` 延迟中断；合并三频 `ALL_STA_INFO` 轮询；修复 `NPU_IRQ_RX_MASK(q)` 跨队列清中断 Bug；`napi/phy0-0` 与 `mt76-npu.0/1` 硬中断同核绑定至 `CPU2/3`；回移 A-MPDU / 64 位 PER 统计修复 | 同机位 A/B/A 6G DL 中位 **`+215~298 Mbps`**、5G DL **`+257~362 Mbps`**；下行 `IPI1` **`-90.3%`**、4 核 CPU **`-11.8%`**；还原真实 16 档聚合统计 | [IRQ 报告](docs/XR1710G-NPU-RX-IRQ-BENCHMARK.md) · [亲和报告](docs/XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md) |
| **复位与上游 MT7996 深度加固**（`8bb54d61` → `52803aed`） | 20 项上游 `mt76` 复位/温控/dup-WTBL/NSS/LDPC/探针清理补丁（`9999m`–`9999zf`）；落地 `scripts/check-firmware-artifacts.sh` 离线门禁（校验 `rootfs` `0755 0/0` 与 SquashFS 零 BCJ） | 满载 `0xb8` 丢包率趋零；两轮探索性 600s 长测通过（Slot B `2952 Mbps` / Slot A `2720 Mbps`，`throt=0`） | [复位加固](docs/XR1710G-RESET-RECOVERY-HARDENING.md) · [上游加固](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md) |
| **全仓 PR 精选硬化**（`20261225-4280407a`） | 分三批实机验证合入 34 项高价值内核/驱动/用户态缺陷修复 + 1 项本地 3 行原生 `luci-app-mlo` RPC 替换：`iwinfo` 32 位高速率溢出、CI 门禁 fail-closed、`mt76` WCID-RCU 发布顺序与 RX/NPU/DMA/IRQ/LED 边界与生命周期修复、Linux 主线 Airoha NPU/PPE 与 `devcoredump` 回移、`rpcd` / `fstools` / `ucode` 资源与悬垂指针修复 | 6G DL **`3639 Mbps`**（1s 峰值 `3801`）、5G DL P4 / P8 均值 **`1393 / 1350 Mbps`**；Slot B 生产确认运行，`AER=0/0`，`dmesg` 零告警 | [2026-12-26 实测报告](docs/XR1710G-20261226-4280407a-BENCHMARK.md) |
| **NPU A-MSDU 空闲代际老化释放**（`20261227-21d922f5` → **`20261227-749c083d`**，当前最新） | `mt76/9999zzr` 升级至 v2 三态原子状态机（`PKG_RELEASE=18`，`IDLE→ARMED→FIRED→IDLE`）：根除重臂竞态窗口、热路径以单条 `atomic_read_acquire()` 替代 `atomic_xchg()`、新增 `fired` 守恒计数并在 `mt76_npu_queue_cleanup()` 补全清理期即时取消；默认 `8000 µs`，零结构体 ABI 变更 | 300+300 低频 TCP（`TCP_NODELAY`）同启动 A/B/A：`p95` 从 `348.1 → 34.7 ms (-90.0%)`（纯空口 `14.85 ms, -95.5%`）、`>100 ms` 从 `39.7% → 0.00%`；6G UL P8 `2705 Mbps`（`0/64 <2G`，峰值 `3193.5`）、DL P8 `2996 Mbps`；`npu1 armed=fired=510` 精确守恒，`dmesg` 零告警 | [W56 报告](docs/XR1710G-20261227-21d922f5-NPU-AMSDU-AGEOUT.md) · [W62 v2 报告](docs/XR1710G-20261227-749c083d-NPU-AMSDU-AGEOUT-V2.md) |

---

<a id="flashing"></a>
## 刷机与快速上线指南

### 1. 先确认正在运行的系统和分区

**本页只适用于已运行兼容 OpenWrt / ImmortalWrt 的 XR1710G。** 原厂 Brightspeed / Gemtek 网页不能直接上传这两个包。先通过有线 SSH 在设备上只读检查：

```sh
cat /tmp/sysinfo/board_name
cat /proc/mtd
for p in /sys/class/mtd/mtd[0-9]*; do
    [ "$(cat "$p/name")" = ubi ] && cat "$p/offset" "$p/size"
done
ubinfo -a
command -v xr-ab && xr-ab status
df -h /tmp
```

| 观察结果 | 操作 |
| --- | --- |
| 已完成 `ab1` 迁移，存在 `fit_a/data_a` 和 `fit_b/data_b`，`xr-ab status` 可识别运行槽 | 走 **A**，只用签名 `.tar`。双槽中的 `fit` 是 R1 救援卷，禁止运行单槽升级。 |
| `gemtek,xr1710g`，已有单槽 `fit`，无 A/B 卷。`chainloader` 后的 `ubi` 偏移为 `7340032`（`0x00700000`），大小为 `460324864`（439 MiB） | 走 **B**，只用 `.itb`。 |
| `gemtek,xr1710g-ubi`、仅有 `bl2` 和 `ubi`、信息不符或无法确认 | **停止**。本仓库的 [另一种 UBI 布局](target/linux/airoha/image/an7581.mk) 从 `0x00020000` 开始。本次单槽包仅声明 `gemtek,xr1710g`、`compat_version=1.0`。不能只凭 YYH、LEDE 等名称判断兼容性。 |

首次迁移双槽涉及串口、二级引导和 UBI 卷重建。先看[引导项目安装指南](https://github.com/nijigenCG/XR1710G-AB-Uboot/blob/main/docs/INSTALL.md)，确认有可用的串口恢复路径及离线分区备份。升级包本身不能完成迁移。

**升级前**，备份配置到电脑，确认 `/tmp` 有足够空间，保持供电和网线连接。下载对应 Release 的固件，核对本页下载表或同一发布页的 SHA-256（双槽 `SHA256SUMS`，单槽 `sha256sums`）。电脑可用 `shasum -a 256 文件名` 或 PowerShell `Get-FileHash 文件名 -Algorithm SHA256`。任一步失败就停止。用 SSH 升级时，可在电脑上运行 `scp -O 固件文件名 root@当前管理地址:/tmp/` 上传原文件（新版 OpenSSH 连接 Dropbear 时用 `-O`）。以下命令在设备上分段执行。

### A. 已安装双槽 A/B

- `xr-ab status` 应显示 `mounts_ok=true`、`env.valid=true`、`env.agreed=true`、`in_trial=false`，且 `running_slot` 与 `env.confirmed` 一致。若 `promoted_this_boot=true`，无论自动还是手动转正，都要先重启到已确认槽再升级或切槽。先处理未完成的试启动。
- **会覆盖备用槽及其配置**。保留配置只迁移指定文件。双槽版禁用了 `sysupgrade`，可从电脑用 `ssh root@当前管理地址 'tar -C / -czf - etc/config' > xr-config.tgz` 另存 UCI 配置，检查归档并妥善保管，其他自定义文件单独备份。
- **LuCI** 进入「系统 → A/B Dual-Slot Upgrade」，默认自动转正并保留配置。上传 `.tar`，校验后核对版本和目标槽，确认写入备用槽并重启。页面和 `verify` 显示的是**目标槽 FIT** 的哈希，整包哈希需另行核对。
- **SSH** 将原包上传到 `/tmp/`，先验签并核对目标槽和版本。

```sh
bundle=/tmp/immortalwrt-nijigencg-20261225-4280407a-pure-ap-xr1710g-ab1.tar
sha256sum "$bundle"
xr-ab verify "$bundle"
```

确认整包哈希匹配、验签成功且目标正确后，在同一 SSH 会话中执行：

```sh
xr-ab stage "$bundle" --mode auto --keep-config 1 && xr-ab reboot
```

**重启后重新连接并运行 `xr-ab status`**。试启动从开机起限时 180 秒。自动模式需连续健康 60 秒，检查挂载、可用空间、三频入桥转发、NPU、`br-lan` 的 IPv4 与至少一个有线转发端口、SSH 22、LuCI HTTP 80 和看门狗。关闭某个频段、改管理端口或只连 Wi-Fi 都可能导致回滚。清空配置时用 `--keep-config 0` 并直连 LAN，按第 2 节访问默认地址。

- 手动验收时，写入前把 `--mode auto` 换成 `--mode trial`。在试启动期限内检查业务，执行 `xr-ab confirm` 请求转正，或 `xr-ab rollback` 放弃试用。`queued=true` 仅表示已排队。
- 核对 `release`、`running_slot` 均为预期值，`in_trial=false`、`env.agreed=true` 且 `env.confirmed` 等于目标槽。超时未转正通常会退回原槽，须复查实际版本。若已进入 R1 救援，电脑直连 LAN3，设 `192.168.255.2/24`，访问 <http://192.168.255.1/>。引导损坏或内核卡死时可能仍需串口。

### B. 兼容单槽升级

在设备执行 `sysupgrade -b /tmp/old-config.tar.gz`，**先把备份下载到电脑并检查**，重启会清空 `/tmp`。同系列可在 LuCI「系统 → 备份与升级」上传 `.itb`，通过校验后保留配置升级。使用 SSH 时，上传到 `/tmp/` 后执行：

```sh
image=/tmp/immortalwrt-nijigencg-20261225-4280407a-pure-ap-airoha-an7581-gemtek_xr1710g-squashfs-sysupgrade.itb
sha256sum "$image"
sysupgrade -T "$image"
```

仅当哈希一致、布局匹配且测试通过，才在同一会话中**二选一**。校验失败不要用 `-F` 或网页强制刷写。单槽没有 A/B 自动回滚。

- 同系列保留配置执行 `sysupgrade -v "$image"`。
- 从兼容的其他系统干净安装执行 `sysupgrade -n -v "$image"`，会清除旧配置。

等待设备自行重启。保留配置时用原管理地址重连，干净安装按下节操作。用 `cat /etc/openwrt_release` 核对版本。

### 2. 首次配置纯 AP

干净安装后没有 DHCP 服务端。先断开上级网络，电脑直连 `lan2`、`lan3` 或 `lan4`（`wan` 默认独立），手动设 `192.168.50.10/24`。访问 <http://192.168.50.1/>，以 `root` 空密码登录，立即设置管理密码。在「网络 → 无线」更改三频的公开默认密码 `12345678`（`ImmortalWrt-2G` / `ImmortalWrt-5G` / `ImmortalWrt-6G`），按所在地选择国家码和允许使用的频段。默认设置为 `US`、5 GHz 信道 44 / 160 MHz、6 GHz 信道 37 / 320 MHz。

示例使用上级路由 `192.168.3.1`、空闲且在 DHCP 地址池外的 AP 地址 `192.168.3.4/24`。将地址换成自己的。只需三个 LAN 口时可保留独立 `wan`，跳过合并端口的操作。

- **LuCI** 在「网络 → 接口」删除 `wan` 和 `wan6` 接口，在「设备」编辑 `br-lan` 加入 `wan`。将 `lan` 设为静态地址，填写掩码、网关和 DNS。可先给电脑增加新网段的临时地址，保存应用后在新地址及时确认，避免 LuCI 超时撤销设置。
- **SSH** 登录 `ssh root@192.168.50.1`，先查 `uci show network`。下例仅用于出厂配置，确认 `network.@device[0].name='br-lan'` 后再执行。前四行用于合并端口。已有自定义配置或设备顺序不同时请用 LuCI。

```sh
uci -q del_list 'network.@device[0].ports=wan'
uci add_list 'network.@device[0].ports=wan'
uci -q delete network.wan
uci -q delete network.wan6
uci set network.lan.proto='static'
uci set network.lan.ipaddr='192.168.3.4'
uci set network.lan.netmask='255.255.255.0'
uci set network.lan.gateway='192.168.3.1'
uci -q delete network.lan.dns
uci add_list network.lan.dns='192.168.3.1'
uci set network.lan.delegate='0'
uci commit network && /etc/init.d/network restart
```

应用后旧连接会中断。**只接一条上联网线**，使用 `lan2` 或已入桥的 `wan`。电脑恢复 DHCP，确认从主路由获得地址，再通过新 IP 登录。若改用 DHCP 客户端管理，在主路由租约表查找并保留 AP 地址。

```sh
ethtool lan2 | grep -E 'Speed|Duplex|Link detected'
iw dev phy0.2-ap0 info | grep -E 'channel|txpower'
wc -l /sys/kernel/debug/ppe/bind
```

上联插 `wan` 时改查 `ethtool wan`。速率和双工取决于链路两端，射频以实际允许值为准。在有线主机与无线客户端之间持续传输时观察 PPE 表项，空闲时为零属正常，其他设备的表项不能证明当前流已卸载。

---

## 已知行为与技术说明

- **默认射频与 NPU 参数（开箱已生效）**：开机自动启用 `npu_tx_band_map=2`（5G/6G 走 PCIe0）、`dl_ofdma=0`（规避多客户端小包导致 5G 锁 MCS 2，如需高密环境测试可修改 `/etc/modules.d/mt7996e`）、5G/6G 默认关闭 TX Beamformer（避免过夜 EHT Sounding 锁速），以及 6G 主动广播探测响应（`20 TU`，可在 UCI 设 `unsol_bcast_probe_resp_interval='0'` 关闭）。
- **已知观察项**：
  1. 满载各组的逐轮 Ping p95 均值为 `0xb8` 12.1–57.8 ms、`0x00` 159.0–237.7 ms。仅凭 TOS 值无法确定实际硬件队列或卸载路径。
  2. 个别冷启动在 2.4 GHz 入桥重连大量 IoT 设备时可能偶发 1 次上游 `mt7996_mac_tx_free` `WARN_ON_ONCE`，不影响稳态队列与吞吐，正持续跟踪。

---

## 自行编译与门禁验证

这里构建**单槽镜像**。签名双槽包还需[双槽项目](https://github.com/nijigenCG/XR1710G-AB-Uboot)的打包流程。Linux 构建依赖见 [CI 工作流](.github/workflows/build-firmware.yml)。

> **文件系统要求**：必须在**标准 POSIX 权限文件系统**（原生 `ext4` 或 `ext4` 回环镜像）中克隆和编译；严禁在强制 `0700` ACL 的 NAS 目录直接构建，否则固件 `rootfs` 权限异常将导致无法启动。

```bash
set -e
git clone https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed.git
cd ImmortalWrt-for-Gemtek-brightspeed
./scripts/feeds update -a
./scripts/feeds install -a
bash scripts/fix-stale-golang-host.sh
FEED_PATCHES_STRICT=1 bash scripts/select-feed-providers.sh
FEED_PATCHES_STRICT=1 bash scripts/apply-feed-patches.sh

cp 1710-ap-only.config .config
make defconfig
make download -j$(nproc)
make -j$(nproc) world

# 检查根目录权限、属主和 XZ 过滤器，再单独读取固件元数据。
out=bin/targets/airoha/an7581
bash scripts/check-firmware-artifacts.sh --config .config --directory "$out"
staging_dir/host/bin/fwtool -i - "$out"/*-gemtek_xr1710g-squashfs-sysupgrade.itb
```

输出目录应只含一份匹配的镜像，核对 `supported_devices` 为 `gemtek,xr1710g`。

---

## 专题文档索引

| 文档 | 内容说明 |
| :--- | :--- |
| [docs/XR1710G-20261226-4280407a-BENCHMARK.md](docs/XR1710G-20261226-4280407a-BENCHMARK.md) | 最新 `20261225-4280407a` 生产固件 6 GHz + 5 GHz 完整基准报告 |
| [docs/BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md) | 历史社区固件（YYH / LEDE）横向对比与 Phase G PCIe0 / eBF 分析 |
| [docs/XR1710G-MU-SLOWDOWN.md](docs/XR1710G-MU-SLOWDOWN.md) | 多客户端小包引发 5 GHz 锁 MCS 2 复现与 `dl_ofdma=0` 规避记录 |
| [docs/XR1710G-NPU-RX-IRQ-BENCHMARK.md](docs/XR1710G-NPU-RX-IRQ-BENCHMARK.md) | Airoha NPU RX IRQ 掩码修复（`9999-41`）同机位 A/B/A 对照报告 |
| [docs/XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md](docs/XR1710G-NPU-NAPI-AFFINITY-AND-STATS.md) | NPU NAPI 同核亲和与 MT7996 A-MPDU / PER 统计纠偏实测 |
| [docs/XR1710G-RESET-RECOVERY-HARDENING.md](docs/XR1710G-RESET-RECOVERY-HARDENING.md) | MT7996 / NPU 整芯片复位与 L1 SER 异常恢复加固 |
| [docs/XR1710G-UPSTREAM-MT7996-HARDENING.md](docs/XR1710G-UPSTREAM-MT7996-HARDENING.md) | 上游 MT7996 温控 / 探针清理 / dup-WTBL / NSS / LDPC 批次加固记录 |

## 鸣谢与协议

感谢 [ImmortalWrt](https://github.com/immortalwrt/immortalwrt) 与 [OpenWrt](https://openwrt.org/) 社区。本项目沿用 [GPL-2.0-only](https://spdx.org/licenses/GPL-2.0-only.html) 开源协议。
