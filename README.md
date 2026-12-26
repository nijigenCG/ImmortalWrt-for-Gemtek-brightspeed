# ImmortalWrt for Gemtek XR1710G — Pure-AP Wi-Fi 7

**简体中文** · [English →](README.en.md)

[![Build Status](https://img.shields.io/github/actions/workflow/status/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/build-firmware.yml?branch=master&label=Build)](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/actions/workflows/build-firmware.yml)
[![Kernel](https://img.shields.io/badge/kernel-6.18.60-blue)](https://www.kernel.org/)
![SoC](https://img.shields.io/badge/SoC-Airoha%20AN7581-orange)
[![License](https://img.shields.io/badge/license-GPL--2.0-green)](https://spdx.org/licenses/GPL-2.0-only.html)

面向 **Gemtek / Brightspeed XR1710G**（Airoha AN7581 四核 A53 + MediaTek MT7996 三频 Wi-Fi 7 + 双 10GbE RTL8261BE）维护的 **ImmortalWrt Pure-AP 纯二层桥接固件**（Linux `6.18.60`，配置 `1710-ap-only.config`）。

**设计原则**：专注极致稳定、低 CPU 占用的有线 ↔ 无线二层高速桥接，把拨号、DHCP、路由与代理留给上级主路由：
- **完整保留硬件转发与 Wi-Fi 7 引擎**：Airoha NPU (`0.1111`) + PPE / L2B + `bridger` eBPF 二层桥接卸载；MT7996 三频 Wi-Fi 7（2.4G / 5G `160 MHz` / 6G `320 MHz`，实机功率 `28 / 30 / 30 dBm`）；开机自动将 5G + 6G 切至 PCIe0 Gen3 x2（`npu_tx_band_map=2`）并固定四核 IRQ / NPU NAPI 同核亲和；轻量 LuCI（Bootstrap）、SSH、Airoha 风扇/NPU 管理及 `iperf3` / `ethtool-full` / `iw` / `tcpdump`。
- **永久精简冗余路由组件**：移除 `dnsmasq*`、`odhcpd*`、`ppp*`、`kmod-nft-fullcone`、`luci-app-firewall`、`luci-theme-argon`、`ruby` 及所有 VPN / 代理 / DDNS / UPnP 插件，杜绝 DHCP 冲突与后台杂音。

---

## 最新固件下载（`20261225-4280407a`）

预编译固件与校验和均发布在 [Releases](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases)，请按设备当前的 U-Boot 类型选择：

| 适用引导 | 最新版本 | 说明与校验（SHA-256） |
| :--- | :--- | :--- |
| **双槽 A/B U-Boot（推荐）**<br>需先刷入 [`XR1710G-AB-Uboot v1.0.0`](https://github.com/nijigenCG/XR1710G-AB-Uboot/releases/tag/v1.0.0) | [`xr1710g-pure-ap-ab-20261225-4280407a`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-ab-20261225-4280407a) | Ed25519 签名双槽包（支持试运行 + 看门狗自动回滚）<br>`.tar`: `bef1170e861b03d22eaa76a1ddabf385d66526c4dd16ad5e11d4a97caa25483d` |
| **原版 / 社区单槽 U-Boot** | [`xr1710g-pure-ap-20261225-4280407a`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-20261225-4280407a) | 标准 `squashfs-sysupgrade.itb`（含 `fwtool` 元数据）<br>`.itb`: `480ce87edf1cdb92aa872473806a9edee78af90592ef043f440455730912212c` |

---

## 实测性能（`20261225-4280407a`）

测试链路：一加 13（`PJZ110`，Wi-Fi 7 2×2，`Dozing` 息屏零亮熄屏干扰）↔ XR1710G（Pure-AP Slot B）↔ `fnOS`（10 GbE，`iperf3 -O 2`，独立端口 `5211`）。完整 20 轮双端报告见 [XR1710G-20261226-4280407a-BENCHMARK.md](docs/XR1710G-20261226-4280407a-BENCHMARK.md)。

| 频段（带宽 / 功率） | 测试项 | 均值 (Mbps) | 1s 峰值 (Mbps) | 并发 VO `0xb8` (p50 / p95) | AP CPU 均值 / 峰值核 | 硬件 PER |
| :--- | :--- | ---: | ---: | :--- | ---: | ---: |
| **6 GHz**（ch37 `320 MHz` / `30 dBm`） | **DL P4 / P8** (各 3×30s) | **3629.8 / 3639.0** | **3801.0** | `10.9–11.5 / 19.8–21.6 ms` | `5.0% / 18.1%` | `0.8–2.6%` |
| **6 GHz**（`Dozing` 息屏） | **UL P4 / P8** (各 2×30s) | **1619.0 / 1869.6** | **2435.0** | `6.4–7.3 / 12.1–12.2 ms` | `1.8% / 4.2%` | `0.9–2.4%` |
| **5 GHz**（ch44 `160 MHz` / `30 dBm`） | **DL P4 / P8** (各 3×30s) | **1393.2 / 1350.0**（稳态 `1443–1461`） | **1537.4** | `12.0–12.5 / 25.6–26.9 ms` | `2.8% / 8.6%` | `3.0–3.9%` |
| **5 GHz**（`Dozing` 息屏） | **UL P4 / P8** (各 2×30s) | **1213.7 / 1288.9** | **1549.8** | `8.4–14.0 / 15.8–57.8 ms` | `1.8% / 3.7%` | `3.6–6.0%` |

- 全程 20 轮零重关联、`AER = 0/0`、`dmesg` 零告警，测后三频温度 `52 / 50 / 51°C`（`throt = 0`）。
- **为什么纯 AP 必须带 `bridger` + PPE**：在同设备历史横向对比（[BENCHMARK_REPORT.md](docs/BENCHMARK_REPORT.md)）中，缺少 `bridger` 二层卸载的社区路由固件在纯 AP 桥接下 `ppe_bind = 0`，`cpu0` 软中断打满（`87%–94%`），6 GHz 下行被压在 `1.1–1.5 Gbps`；本固件全程硬件卸载，吞吐翻倍以上且整机 CPU 仅 `2%–5%`。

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
| **全仓 PR 精选硬化**（**`20261225-4280407a`**，当前最新） | 分三批实机验证合入 34 项高价值内核/驱动/用户态缺陷修复 + 1 项本地 3 行原生 `luci-app-mlo` RPC 替换：`iwinfo` 32 位高速率溢出、CI 门禁 fail-closed、`mt76` WCID-RCU 发布顺序与 RX/NPU/DMA/IRQ/LED 边界与生命周期修复、Linux 主线 Airoha NPU/PPE 与 `devcoredump` 回移、`rpcd` / `fstools` / `ucode` 资源与悬垂指针修复 | 6G DL **`3639 Mbps`**（1s 峰值 `3801`）、5G DL 稳态 **`1443–1461 Mbps`**；Slot B 生产确认运行，`AER=0/0`，`dmesg` 零告警 | [2026-12-26 实测报告](docs/XR1710G-20261226-4280407a-BENCHMARK.md) |

---

## 刷机与快速上线指南

> **刷前须知（必读）**
> 1. 本仓库固件面向**已切换至 UBI 2.0 布局（`ubi` 起始 `0x00700000`、大小 `439 MiB`）的 OpenWrt / ImmortalWrt 环境**；**请勿**在 Brightspeed / Gemtek 原厂系统网页直接上传 `.itb` 或 `.tar`。
> 2. **单槽与双槽固件严禁混刷**：
>    - 已刷入双槽 A/B U-Boot（[`XR1710G-AB-Uboot v1.0.0`](https://github.com/nijigenCG/XR1710G-AB-Uboot/releases/tag/v1.0.0)）的设备，**只能**刷双槽签名包 `*-xr1710g-ab1.tar`（通过 LuCI A/B 页面或 `xr-ab`），**禁止**使用单槽 `sysupgrade` 刷 `.itb`。
>    - 仍为原版/社区单槽 U-Boot 的设备，**只能**刷单槽 `*-sysupgrade.itb`。如需从单槽迁移至双槽 A/B（需首次备份 `mtd0..3`、`factory`、`provisioning`，严禁改动 `mtd0..2`），请按 [`XR1710G-AB-Uboot/docs/INSTALL.md`](https://github.com/nijigenCG/XR1710G-AB-Uboot/blob/main/docs/INSTALL.md) 操作。

### 1. 升级 / 刷入固件

#### 情况 A：已安装双槽 A/B U-Boot（推荐，免串口自动回滚）

下载最新 `*-xr1710g-ab1.tar` 并先在电脑核对 `SHA256SUMS`，随后任选以下一种方式升级：

- **方式 1：LuCI 网页一键升级（推荐）**
  1. 进入 LuCI **系统 → A/B Dual-Slot Upgrade**。
  2. 保持默认策略（**健康满 60 秒自动转正，异常自动回滚**）与保留配置选项，上传签名包 `*-xr1710g-ab1.tar` 并校验。
  3. 弹窗核对目标槽位、版本与 SHA-256 后点击确认刷写非活动槽并重启。新槽连续通过 6 项健康检查（挂载、三频转发、NPU、有线上联、SSH、LuCI）满 60 秒即自动转正；若异常则看门狗自动回滚原槽。

- **方式 2：SSH 命令行（`xr-ab`）**
  上传 `*-xr1710g-ab1.tar` 到设备 `/tmp/` 后执行（注意：**升级包路径在前，选项在后**）：
  ```sh
  xr-ab status                                                            # 查看当前活动槽位与健康状态
  xr-ab verify /tmp/immortalwrt-*-xr1710g-ab1.tar                         # 校验 Ed25519 签名与 FIT/DTB
  # 自动转正（推荐，60 秒健康全绿自动转正，异常自动回滚）：
  xr-ab stage /tmp/immortalwrt-*-xr1710g-ab1.tar --mode auto --keep-config 1
  xr-ab reboot

  # 如需手动验收转正，将 --mode auto 改为 --mode trial，重启验证后执行：
  # xr-ab confirm     # 确认转正（或 xr-ab rollback 立即回滚）
  ```
  > **注意**：若当前启动是由 `--mode trial` 手动 `xr-ab confirm` 转正的，需重启一次进入已确认槽位后再执行下一次 `xr-ab stage`。若极端情况下双槽均无法启动，U-Boot 会自动进入 **R1 Web 救援**（网线直连 **LAN3**，电脑设静态 IP `192.168.255.2/24`，访问 `http://192.168.255.1/` 或运行 `xr1710g-rescue.sh/.ps1`）。

#### 情况 B：原版 / 社区单槽 U-Boot（`sysupgrade`）

本固件与社区 `gemtek,xr1710g`、`YYH` (`gemtek,xr1710g-ubi`)、`xmiqz` LEDE 使用完全一致的 SPI-NAND UBI 2.0 布局。上传 `*-squashfs-sysupgrade.itb` 到 `/tmp/` 后先校验再刷写：

```sh
sha256sum /tmp/immortalwrt-*-squashfs-sysupgrade.itb   # 核对与 Release SHA-256 一致
sysupgrade -T /tmp/immortalwrt-*-squashfs-sysupgrade.itb
```
- **同系列升级（保留 Pure-AP 配置）**：在 LuCI「系统 → 备份与升级」上传，或 SSH 执行：
  ```sh
  sysupgrade -v /tmp/immortalwrt-nijigencg-20261225-4280407a-pure-ap-airoha-an7581-gemtek_xr1710g-squashfs-sysupgrade.itb
  ```
- **从 YYH / LEDE 跨分支首次刷入（强制不保留旧路由配置，防止带入冲突项）**：
  ```sh
  sysupgrade -b /tmp/old-config-backup.tar.gz          # 建议先备份旧配置到本地
  sysupgrade -F -v -n /tmp/immortalwrt-nijigencg-20261225-4280407a-pure-ap-airoha-an7581-gemtek_xr1710g-squashfs-sysupgrade.itb
  ```

### 2. 全新刷入后的首次连入与 3 分钟配成 Pure-AP

全新刷入（或 `sysupgrade -n` / `--keep-config 0`）后，**本固件不含 DHCP 服务端**，电脑/手机不会自动分配 IP：

| 项目 | 出厂默认值 |
| :--- | :--- |
| 管理地址 / 登录 | `http://192.168.50.1`（SSH `:22`），用户 `root`，**密码为空**（首次登录请立即改密） |
| 默认网口 | `lan2` / `lan3` / `lan4` 在 `br-lan`；`wan` 为独立口（防火墙拒绝入站，**首次请连 `lan2`–`lan4` 或默认 Wi-Fi**） |
| 默认 Wi-Fi（国家码 `US`） | `ImmortalWrt-2G` / `ImmortalWrt-5G`（ch44 `160 MHz`） / `ImmortalWrt-6G`（ch37 `320 MHz`），统一密码 **`12345678`** |

**快速上线步骤**：
1. 给电脑手动配置静态 IP `192.168.50.10 / 255.255.255.0`，网线接入 `lan2`–`lan4`（或连默认 Wi-Fi）。
2. 将全部 4 个网口（双 10GbE `wan`+`lan2` 与双 1GbE `lan3`+`lan4`）合并到 `br-lan`，并把管理地址改为主路由同网段（以主路由 `192.168.3.1`、AP 管理 IP `192.168.3.4/24` 为例）：
   - **LuCI 网页操作**：访问 `http://192.168.50.1`（空密码）→「系统 → 管理权」设置 `root` 密码 →「网络 → 接口」删除 `wan` / `wan6` →「网络 → 接口 → 设备」编辑 `br-lan` 勾选添加 `wan` → 编辑 `lan` 改为主路由同网段静态 IP（填网关与 DNS）或切换为 DHCP 客户端，保存并强制应用。
   - **SSH 一键命令**（`ssh root@192.168.50.1`）：
     ```sh
     passwd
     uci -q del_list network.@device[0].ports='wan'
     uci add_list network.@device[0].ports='wan'
     uci -q delete network.wan
     uci -q delete network.wan6
     uci set network.lan.proto='static'
     uci set network.lan.ipaddr='192.168.3.4/24'
     uci -q delete network.lan.netmask
     uci set network.lan.gateway='192.168.3.1'
     uci -q delete network.lan.dns
     uci add_list network.lan.dns='192.168.3.1'
     uci set network.lan.delegate='0'
     uci commit network && /etc/init.d/network restart
     ```
     > 如需由主路由 DHCP 自动分配管理 IP，将 `network.lan` 几行替换为 `uci set network.lan.proto='dhcp'` 并删除 `ipaddr/netmask/gateway/dns` 即可。
3. 在 LuCI「网络 → 无线」修改三频 SSID 与密码（**建议保持 5G / 6G TX Beamformer 为关闭状态**），把电脑改回自动获取 IP，将 XR1710G 任意 10GbE 网口（`wan` 或 `lan2`）接入上级主路由或交换机，之后通过新管理 IP 访问。

**上线后快速自检（确认万兆、射频与硬件卸载生效）**：
```sh
ethtool lan2 | grep -E 'Speed|Link detected'          # 上联插 wan 口则改查 ethtool wan，应为 10000Mb/s Full
iw dev phy0.2-ap0 info | grep -E 'channel|txpower'    # 确认 6G 320 MHz / 30 dBm
wc -l /sys/kernel/debug/ppe/bind                      # 有流量时应 > 0（硬件卸载生效）
```

---

## 已知行为与技术说明

- **默认射频与 NPU 参数（开箱已生效）**：开机自动启用 `npu_tx_band_map=2`（5G/6G 走 PCIe0）、`dl_ofdma=0`（规避多客户端小包导致 5G 锁 MCS 2，如需高密环境测试可修改 `/etc/modules.d/mt7996e`）、5G/6G 默认关闭 TX Beamformer（避免过夜 EHT Sounding 锁速），以及 6G 主动广播探测响应（`20 TU`，可在 UCI 设 `unsol_bcast_probe_resp_interval='0'` 关闭）。
- **已知观察项**：
  1. 满载测速下，硬件卸载绑定流与高优先 `TOS 0xb8`（VO）探针保持低时延（`p50 ~11 ms` / `p95 ~20 ms`），但未走 PPE 的普通 `TOS 0x00`（BE）慢路径仍存在 `~200 ms` 长尾。
  2. 个别冷启动在 2.4 GHz 入桥重连大量 IoT 设备时可能偶发 1 次上游 `mt7996_mac_tx_free` `WARN_ON_ONCE`，不影响稳态队列与吞吐，正持续跟踪。

---

## 自行编译与门禁验证

> **文件系统要求**：必须在**标准 POSIX 权限文件系统**（原生 `ext4` 或 `ext4` 回环镜像）中克隆和编译；严禁在强制 `0700` ACL 的 NAS 目录直接构建，否则固件 `rootfs` 权限异常将导致无法启动。

```bash
git clone https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed.git
cd ImmortalWrt-for-Gemtek-brightspeed
./scripts/feeds update -a && ./scripts/feeds install -a
FEED_PATCHES_STRICT=1 bash scripts/select-feed-providers.sh
FEED_PATCHES_STRICT=1 bash scripts/apply-feed-patches.sh

cp 1710-ap-only.config .config
make defconfig
make download -j$(nproc)
make -j$(nproc) world

# 刷机前离线门禁：自动检查 rootfs 0755 0/0、SquashFS XZ 零 BCJ 与 fwtool 元数据
scripts/check-firmware-artifacts.sh --config 1710-ap-only.config
```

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
