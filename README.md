# ImmortalWrt for Gemtek XR1710G — Pure-AP Wi-Fi 7

**简体中文** · [English →](README.en.md)

[![NO CLAUDE — MITNC-1.0](https://img.shields.io/badge/NO_CLAUDE-MITNC--1.0-d73a49?style=for-the-badge)](LICENSE-MITNC-1.0.md)
[![Build Status](https://img.shields.io/github/actions/workflow/status/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/build-firmware.yml?branch=master&label=Build&style=for-the-badge)](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/actions/workflows/build-firmware.yml)
[![Kernel](https://img.shields.io/badge/kernel-6.18.60-blue?style=for-the-badge)](https://www.kernel.org/)
![SoC](https://img.shields.io/badge/SoC-Airoha%20AN7581-orange?style=for-the-badge)
[![Upstream License](https://img.shields.io/badge/Upstream-GPL--2.0--only-2ea44f?style=for-the-badge)](COPYING)

> [!CAUTION]
> **🚫 NO CLAUDE 协议声明 — [`MITNC-1.0（MIT + NO CLAUDE）`](LICENSE-MITNC-1.0.md)** (`SPDX-License-Identifier: LicenseRef-MITNC-1.0`)
>
> 本仓库中由 `nijigenCG` 拥有且可独立许可的原创文档、测试报告、脚本及资料（“Covered Materials”）采用 **[MITNC-1.0 — MIT + NO CLAUDE](LICENSE-MITNC-1.0.md)** 协议：
>
> 1. **禁止 Anthropic 使用**：不向 **Anthropic, PBC**、其关联方及代表其行事的任何主体授予访问、获取、复制或以任何目的使用受覆盖材料的许可。
> 2. **全面禁止 Claude 相关用途**：任何接收方不得直接或间接将受覆盖材料或其任何部分提供、提交、开放或用于 **Anthropic 的 Claude 模型、Claude Code**，或任何使用 Claude 的服务、工具、Agent、集成与工作流（包括通过 API、中介或第三方托管进行的索引、检索、分析、生成、代码转换/执行、训练、微调与评估）。
> 3. **适用边界**：仅适用于可独立于 ImmortalWrt / OpenWrt 及其衍生作品单独许可的 `nijigenCG` 原创独立材料；不对受 [`COPYING`](COPYING)、[`LICENSES/`](LICENSES/) 或其他上游/第三方条款约束的代码及其修改施加附加限制。完整协议正文见 **[LICENSE-MITNC-1.0.md](LICENSE-MITNC-1.0.md)**。
>
> *English notice: Standalone original materials owned by `nijigenCG` are licensed under [**MITNC-1.0 — MIT + NO CLAUDE**](LICENSE-MITNC-1.0.md). No permission is granted to Anthropic, PBC, and no recipient may directly or indirectly provide or use Covered Materials with Claude models, Claude Code, or any Claude-powered service, tool, agent, integration, or workflow. Upstream ImmortalWrt / OpenWrt materials remain governed by [`COPYING`](COPYING) (`GPL-2.0-only`).*

这套固件将 **Gemtek / Brightspeed XR1710G** 用作三频 Wi-Fi 7 接入点。上级路由器负责 DHCP、路由和拨号。清空配置后 AP **不提供 DHCP 服务**，首次设置请使用网线直连。

AN7581 通过 NPU/PPE 和 `bridger` 加速双万兆网口与 MT7996 无线之间的二层桥接。纯 AP 版保留 LuCI、SSH 和诊断工具，使用 Linux 6.18.60 与 [1710-ap-only.config](1710-ap-only.config)。

[升级与首次登录](#flashing) · [最新实测报告](docs/XR1710G-20270101-ab4b55cd-WA-PS-MSDU.zh.md) · [文档索引](docs/README.md) · [更新日志](CHANGELOG.md)

## 固件下载（`20270101-ab4b55cd-wa-ps-msdu`）

预编译固件与校验和均发布在 [Releases](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases)，**[下载前先核对分区与槽位](#flashing)**。两个包都不能从原厂系统直接安装。（注：`20270101-ab4b55cd-wa-ps-msdu` 已完成单变量阶梯对照、冷启动 WA SRAM 读回、转正 Slot B 生产与全项回归复测；`20261228-86bd24c7` 已撤回排除，请勿使用。）

| 适用引导 | 当前版本 | 说明与校验（SHA-256） |
| :--- | :--- | :--- |
| **已完成双槽 A/B 迁移**<br>配套引导  [`XR1710G-AB-Uboot v1.0.0`](https://github.com/nijigenCG/XR1710G-AB-Uboot/releases/tag/v1.0.0) | [`xr1710g-pure-ap-ab-20270101-ab4b55cd`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-ab-20270101-ab4b55cd) | Ed25519 签名双槽生产包（在 `f1eb1e5d` 底座上通过原生 `MCU_WA_EXT_CMD(0x0f)` 根治 NPU 卸载下 `WA StaRec PsCtrl` `PM=1` 丢包，0 `TXFREE`/AER）<br>`.tar`: `ab23482925c202af613d0aafdb2ba3a10f9c396f4a672fc6dffd135ad94b8775` |
| **兼容单槽 `gemtek,xr1710g`** | [`xr1710g-pure-ap-20261227-749c083d`](https://github.com/nijigenCG/ImmortalWrt-for-Gemtek-brightspeed/releases/tag/xr1710g-pure-ap-20261227-749c083d) | 标准 `squashfs-sysupgrade.itb`（`20261230-f1eb1e5d` 暂未单独构建单槽 `.itb`，单槽设备请暂用上一版 `749c083d`）<br>`.itb`: `c24b25e6c4988c35051441b48ea68e078d03aa9133c2474d8a818068f50fc90f` |

## 优化带来了什么

- **原生根治 NPU 卸载下 MT7996 WA `StaRec PsCtrl` 丢包（`20270101-ab4b55cd-wa-ps-msdu` 实测）。** 通过 WA 原生 `MCU_WA_EXT_CMD(0x0f)` 在 NPU 卸载下将每节电终端缓冲上限由 `128` 提至 `2048`（零闭源固件改写；经 `5.5 ms` 高频 PLE 采样证实双机重叠休眠峰值仅 `38.0%–42.1%`、第二台并发终端 20 ms 交互 P95 `3.9–4.2 ms` 零恶化）。真实后台扫描下 6 GHz 丢包由 `10,240–15,788` 降至 **`0`（`-100%`）**，吞吐提升 **`+16.38%–+28.40%`**（`min_1s` **`+71.2%–+141.5%`**，`retx/GiB` **`-69.5%–-82.6%`**），稳态 6 GHz DL 保持 `3,528–3,567 Mbps`、6 GHz UL `1,954.30 Mbps`（`+7.66%`）。[详细验证报告](docs/XR1710G-20270101-ab4b55cd-WA-PS-MSDU.zh.md)
- **核心无线/NPU/WM 固件层并根治 `TXFREE` 与 NPU 越界（`20261230-f1eb1e5d-absorb-yyh` 实测）。** 引入 MT7996 RV32IMAC 4 项 WM 固件叠加（`bf_muru`/`rro_ba_fix`/`pp_ctrl_guard`/`dpd_restore_fix`）、AN7581 `npu-txbufid` 26→56 KiB 越界修复、16,384 NPU HW Token 扩容、双 PPE Egress MTU 与 12 项 `mt76` 修复。同日同机位对照中 6 GHz DL 中位由 `3,315.08` 提至 **`3,630.26 Mbps`（`+9.51%`）** 并消除 `1.65 Gbps` 中途掉速，5 GHz UL 提至 **`1,403.06–1,508.70 Mbps`（`+15.35%–+24.04%`、重传降 41–54%）**，冷机生产态 6 GHz UL 达 **`2,115.53 Mbps`（`+11.21%`、重传降 56%）**，10/10 启动 **0 `mt7996_mac_tx_free`**。[详细验收与复测报告](docs/XR1710G-20261230-f1eb1e5d-ABSORB-YYH.zh.md)
- **满载时小请求更少卡顿（`20261227-749c083d` 沿用至今）。** 开启 NPU A-MSDU 空闲 8 毫秒三态原子状态机释放后，后台约 1.6 Gbps 上传时低频 `TCP_NODELAY`（写入前计时）`p95` 从 **348.07 降至 34.69 ms**（`119/300 → 0/300 >100 ms`）。[测试方法与边界](docs/XR1710G-749c083d.md)
- **历史对照中下载提速与减核开销。** 早期中断分核、NPU 接收中断修复与 NAPI 同核（下行 IPI1 降 90.3%）均已沉淀至当前基线，各阶段增益不直接相加。[历史对照](docs/README.md)

## `20261230-f1eb1e5d-absorb-yyh` 实测（2026-12-31）

一加 13（亮屏 + `hi-perf`）↔ XR1710G 双槽版 ↔ 万兆 NAS，`iperf3 -P 8 -t 20 -O 2`，3 轮接收端中位数（Mbps）：

| 频段与方向 | Slot B 基线 (`749c083d`) | Slot A 同日试跑 (`f1eb1e5d`) | Slot A 转正后冷机复测 (`f1eb1e5d`) | 关键变化 |
|---|---:|---:|---:|---|
| 6 GHz DL · 320 MHz | 3,315.08 | **3,630.26** (`+9.51%`) | **3,450.03** (`+4.07%`, `-59 dBm`) | 消除 `1.65G` 掉速，单秒峰 `3,788 Mbps`，AP CPU `4.78–5.57%` |
| 6 GHz UL · 320 MHz | 1,902.34 | 1,747.97（热机末段） | **2,115.53** (`+11.21%`, `-59 dBm`) | 冷机首测最高 `2,241 Mbps`，重传 `-56%` |
| 5 GHz UL · 160 MHz | 1,216.30 | **1,403.06** (`+15.35%`) | **1,508.70** (`+24.04%`, 7 STA) | 重传 `-41%` 至 `-54%`，最高单秒 `2,095 Mbps` |
| 5 GHz DL · 160 MHz | 1,457.00 | 1,392.77（均值 `1,430.90`） | 1,158.95（7 STA / 40 MHz CCA） | 3 STA 空闲轮达 `1,599.77 Mbps`（峰 `1,867 Mbps`） |

完整 36 轮逐轮数据、芯片内 WM 遥测与已知边界见 [20261230-f1eb1e5d 验收报告](docs/XR1710G-20261230-f1eb1e5d-ABSORB-YYH.zh.md)；上一版 `749c083d` 52 轮长测见 [XR1710G-749c083d.md](docs/XR1710G-749c083d.md)。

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
bundle=/tmp/immortalwrt-nijigencg-20270101-ab4b55cd-wa-ps-msdu-pure-ap-xr1710g-ab1.tar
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
image=/tmp/immortalwrt-nijigencg-20261227-749c083d-pure-ap-airoha-an7581-gemtek_xr1710g-squashfs-sysupgrade.itb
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

## 默认设置与取舍

- `npu_tx_band_map=2` 将 5、6 GHz 发送映射到 WDMA0。NPU A-MSDU 空闲释放默认 8000 µs。
- `dl_ofdma=0` 用于规避 5 GHz 持续降速。它会关闭**全部三个频段**的下行 OFDMA，密集终端场景可能损失效率。[双机对照](docs/XR1710G-MU-SLOWDOWN.md)
- 5、6 GHz 为兼容性关闭发射波束成形，保留接收能力。6 GHz 主动广播探测响应间隔为 20 TU。请按当地允许的频段和功率配置。
- `20261230-f1eb1e5d` 通过 `9999zzw` 在冷启动/复位时跳过 NPU 独占的 `TXFREE`/RRO 环，10/10 次实机启动均未再出现 `mt7996_mac_tx_free` 告警。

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

[技术报告与平台资料索引](docs/README.md) · [版本变更](CHANGELOG.md)

## 鸣谢与协议

- **原创独立资料（NO CLAUDE 协议）**：本项目由 `nijigenCG` 原创且可独立许可的文档、报告、脚本与资料采用 **[MITNC-1.0 — MIT + NO CLAUDE](LICENSE-MITNC-1.0.md)**（`SPDX-License-Identifier: LicenseRef-MITNC-1.0`），明确禁止 Anthropic, PBC 及其关联方使用，并禁止任何接收方直接或间接将受覆盖材料用于 Claude 模型、Claude Code 或任何使用 Claude 的服务、工具、Agent、集成与工作流。
- **上游与衍生代码**：感谢 [ImmortalWrt](https://github.com/immortalwrt/immortalwrt)、[OpenWrt](https://openwrt.org/) 社区以及 [YYH2913/openwrt](https://github.com/YYH2913/openwrt)（`20261230-f1eb1e5d` 吸收的 MT7996 RV32 WM 叠加框架与相关无线/NPU/PPE 修复已保留全部原始作者署名）。上游源码及其衍生修改继续沿用 [GPL-2.0-only](https://spdx.org/licenses/GPL-2.0-only.html)（见 [`COPYING`](COPYING) 与 [`LICENSES/`](LICENSES/)）及各自原始许可条款，不受 `MITNC-1.0` 附加限制影响。
