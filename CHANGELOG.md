# 更新日志

**简体中文** · [English](CHANGELOG.en.md) · [文档中心](docs/README.md)

## 2027-01-01

- `ab4b55cd`（`20270101-ab4b55cd-wa-ps-msdu`，`mt76` r20）新增原生驱动补丁 `9999zzzd`，在 MT7996 启用 Airoha NPU 卸载时于固件初始化（冷启动与 L2 SER 恢复）下发 WA 原生 `MCU_WA_EXT_CMD(0x0f)`，将每节电终端缓冲上限 `g_u4PerPsStaMaxMsduNum` 由默认 `128` 提升至 `2048`（零闭源固件改写；经 Plan B `5.5 ms` 高频 PLE 采样与双机重叠休眠验证峰值 `38.0%–42.1%`、第二台并发终端交互延迟 `3.9–4.2 ms` 零恶化）。
- [硅级定位、阶梯对照与生产态复测](docs/XR1710G-20270101-ab4b55cd-WA-PS-MSDU.zh.md)：彻底消除 5 GHz / 6 GHz 后台扫描与微休眠期间的 `WA StaRec PsCtrl`（`TXFREE STAT=2`）成批丢包（`10,240–15,788 → 0`，`-100%`）；6 GHz 扫描窗吞吐提升 **`+16.38%–+28.40%`**（`min_1s` `+71.2%–+141.5%`，`retx/GiB` `-69.5%–-82.6%`），生产态 6 GHz DL 稳态 `3,528–3,567 Mbps`、6 GHz UL `1,954.30 Mbps`（`+7.66%`）、36 台 2.4G IoT 稳定在线、零 AER/零 `dmesg` 告警；已转正 Slot B 生产并发布双槽签名包（Slot A 完整保留 `20261230-f1eb1e5d` 备槽）。

## 2026-12-30 / 2026-12-31

- `f1eb1e5d`（`20261230-f1eb1e5d-absorb-yyh`，`mt76` r19）吸收 `YYH2913/openwrt@47ba4879` 的 MT7996 RV32IMAC 4 项 WM 固件叠加层（`bf_muru` / `rro_ba_fix` / `pp_ctrl_guard` / `dpd_restore_fix`）、AN7581 `npu-txbufid` 26→56 KiB 越界修复、16,384 NPU HW Token 扩容、双 PPE Egress MTU 与 12 项 `mt76` 驱动修复，同时完整保留本仓 AB1 双槽安全、`bridger` eBPF 与 8 ms 三态原子 NPU A-MSDU 老化状态机。
- [同日 24 轮对照与 12 轮冷机生产态复测](docs/XR1710G-20261230-f1eb1e5d-ABSORB-YYH.zh.md)：6 GHz DL 提至 `3,630.26 Mbps`（`+9.51%`，消除 `1.65 Gbps` 掉速），冷机 6 GHz UL 提至 `2,115.53 Mbps`（`+11.21%`，重传 `-56%`），5 GHz UL 提至 `1,403.06–1,508.70 Mbps`（`+15.35%–+24.04%`），10/10 次启动零 `mt7996_mac_tx_free` / 零 AER；已转正 Slot A 生产并发布双槽签名包。

## 2026-12-27

- `21d922f5` 对两个 NPU 接收队列增加空闲定时检查，避免主机等待已被 PPE 转发的后续子帧。默认 8000 µs。
- `749c083d` 用三态原子状态机协调计时器重启与回调，补充触发次数和退出清理。两种布局分别发布，见[安装指南](README.md#flashing)。
- [同版开关对照与双频复测](docs/XR1710G-749c083d.md)显示负载下小流量 TCP P95 降低约 90%，两频段上传仍有波动。

## 2026-12-25

`41f8ddf`、`0874ae2`、`4280407` 分批修正 iwinfo 高速率显示、构建产物检查、驱动并发及 NPU、PPE、DMA 清理，并更新用户态组件和 LuCI 无线状态查询。[旧版实测](docs/XR1710G-20261226-4280407a-BENCHMARK.md)

## 2026-12-18 至 2026-12-22

修复跨队列中断误清，将 NPU 中断与 NAPI 线程同核，修正 A-MPDU 档位、A-MSDU 共享计数及错误率溢出。加固复位、温控、站点表及速率协商，增加根文件系统权限和压缩格式检查。[分项对照](docs/README.md)

## 2026-11 至 2026-12 中旬

纯 AP 保留二层硬件转发，调整 5/6 GHz 发送路径及中断分核。为兼容性关闭 5/6 GHz 发射波束成形，针对多终端小包后 5 GHz 锁速，在 NPU 配置下默认关闭三频下行 OFDMA。[规避措施与代价](docs/XR1710G-MU-SLOWDOWN.md)

## 2026-10-08

### 同步 ImmortalWrt 上游至 6.18.54

- 合并 `immortalwrt/immortalwrt` 的 306 个上游提交，内核补丁基线从 6.18.52
  推进到 6.18.54。
- 上游将 RTL8261C/D 的 LED 支持从 `hack-6.18/750-*` 迁出，改为新增
  `pending-6.18/721-02-net-phy-realtek-add-LED-support-for-RTL8261C-D.patch`
  并补齐亮度、极性和使能位处理，因此删除本地已无用的 `hack-6.18/750-*`。
- `pending-6.18/737-02` phylink PCS 补丁改用上游版本：本地此前的 v15 写法
  与上游 v3 写法功能完全等价，而上游版本已按 6.18.54 基线校订行号。
- `pending-6.18/743` RTL8261N USXGMII SerDes 补丁保留本地的 `sds_work`
  竞态修复语义（`READ_ONCE`/`WRITE_ONCE` 发布顺序，以及每次寄存器访问前和
  重新排队前的 disable 检查），叠加在上游的行号框架之上。

### 修正路由式 IPTV 组播丢包（引入 PonWrt #29）

- 引入 `pbs05/ponwrt#29` 的 `airoha: restore opt-in fraglist GRO` 修复。上游
  `hack-6.18/600` 把 `NETIF_F_GRO_FRAGLIST` 设为默认开启后，fraglist GRO 会把
  同流连续 UDP 报文合并成保留 DF 标志的超大 skb，该 skb 经 IPv4 组播路由转发
  时在 `ipmr_prepare_xmit()` 被静默丢弃，导致高码率 IPTV 流大量丢包（组播不可
  分片、无法收到 ICMP 错误，只有 `FragFails` 递增）。
- 新增 `target/linux/airoha/patches-6.18/980-revert-fraglist-gro-by-default.patch`，
  在 airoha target 内把 fraglist GRO 恢复为 opt-in 默认关闭，不改动通用补丁。
- 该修复只影响 `NETIF_F_GRO_FRAGLIST` 软件路径，与 XR1710G 的
  `NETIF_F_GRO_HW` 硬件 GRO（916-02 补丁）互不影响。

## 2026-10-01

### XG2010G FIT 动态扩容与产物检查

- 修正将当前 339-LEB `fit` 动态卷误当成固定分区上限的问题。U-Boot 和
  sysupgrade 都会保留 `fip`、`ubootenv`、`ubootenv2`、`factory`，删除
  `rootfs_data` 后按新镜像大小重建 `fit`；因此将构建上限调整为 U-Boot
  `0x90000000`/`0x94000000` 双缓冲允许的 64 MiB。
- GitHub Actions 和远程 world 构建现在逐一检查所选设备的 sysupgrade ITB，
  防止 `check-size` 删除超限镜像后仍把仅生成 manifest 的构建报告为成功。

## 2026-09-30

### XG2010G 固件生成与 ONU 包改名

- 将 XG2010G 配置选择从 `luci-app-pon` 更新为改名后的 `luci-app-onu`，并同步
  XR1710G 的隔离规则和文档引用。
- 禁用 XG2010G 的 initramfs 目标，避免并行构建时 initramfs 内核覆盖普通内核，
  随后又在 FIT 中追加 squashfs，造成固件尺寸重复并被 `IMAGE_SIZE` 检查删除。
- XG2010G 不再选择 `luci-theme-glass`，XR1710G 配置继续提供该主题。
- profile 隔离检查现在要求 `luci-app-onu`，并拒绝 XG2010G 配置重新启用
  initramfs。

## 2026-09-28

### XG2010G PON 用户态与 LuCI

- 切换 `pon_userspace` feed 源以匹配新版 `luci-app-pon`。
- 使用新版 `luci-app-pon` 的“网络 → ONU”菜单，按状态、硬件身份、认证配置、
  IPTV、语音和诊断组织页面。
- IPTV 页面、ACL、UCI 配置和应用服务已并入 `luci-app-pon`，从 XG2010G
  配置中移除已废弃的独立 `luci-app-iptv` 包选择。
- `pon_userspace` feed 和 `luci-app-pon` 仅由 XG2010G 的 `2010.config` 启用，
  XR1710G 的 `1710.config` 明确保持禁用。

## 2026-09-23

本条目覆盖 XR1710G 从 `20260916-e8702ccc61` 到 `b94f6f29b3` 的变更。同期
XG2010G 专属的 PON、ToD、BoB 和 PCM/语音功能不计入 XR1710G 运行面。

### 上游同步

- 合并 ImmortalWrt `master` 至 `b80b090e8e`，本地 merge commit 为
  `b94f6f29b3`；此前还通过 `669668ec3e` 和 `ba2d9bc4f3` 引入上游。
- Linux 6.18 从 `.44` 更新到 `.52`，包含 6.18.45 至 6.18.52 的稳定版
  修复，并同步刷新 Airoha、Realtek PHY 和通用内核补丁上下文。
- 引入 Airoha 上游改动，包括 Quantum Fiber Q1000K、RX ring 扩容、
  AN7583 PCIe Gen3 PHY，以及 phylink/PCS 相关修复。
- 引入 netifd、mac80211、procd、odhcpd、dnsmasq、dropbear 和 comgt
  等共享软件包更新；其中 mt76 TX worker CPU 绑定和流卸载修复对 XR1710G
  的无线与转发路径有直接影响。

### XR1710G 设备与网络

- 为 XR1710G 的 Airoha I2C 控制器设置 `airoha,airoha-i2c` 兼容项和
  400 kHz 总线频率，继续支持 NCT7802 硬件监控。
- 增加 AN7581 10G PCS link bring-up 修复，覆盖 JCPLL/TCLVAR、PCS
  restart 和按接口跟踪 PCS 状态。
- 同步 phylink PCS 到 v15 API：PCS provider 使用引用计数式
  acquire/release，PCS list 由 state mutex 保护，并补齐 PCS disable、
  link down 和 major configuration 强制重建路径。
- 修复 RTL8261BE/RTL8261N USXGMII SerDes reset work 与 PHY teardown
  的竞态：PHY 离开 running 状态时禁止并停用 delayed work，阻止旧 work
  在设备关闭后继续访问 SerDes 或重新排队。
- Airoha MAC 在共享 QDMA 停止后断开 PHY，避免重新打开接口时复用已被
  teardown 的 link state。
- 将 MT7996 板级默认值、无线缓冲区、PPE reload 和 packet steering
  移入 `airoha-an7581-mt7996-board`，由 XR1710G/W1700K 选择。
- 明确排除 PON firmware/manager、xPON、GPON IGMP、PON VLAN、ToD 和
  PCM/语音组件，避免 XG2010G 功能进入 XR1710G 镜像或内核配置。
- 对照 `immortalwrt_pon` 的 `675-01`、`675-02` 和 `675-09` 补充桥接
  conntrack 的 PPPoE、PPPoE-in-Q 和双层 VLAN（内层 802.1Q，外层
  802.1Q/802.1ad）跟踪；修复非零 network offset 下的 L3/L4 校验和计算。
- 在 XR1710G 的 XFRM/SOE flow offload 补丁之后检查 `nft_thoff()`：
  未解析 L4 偏移时跳过卸载，保留软件转发，避免双层 VLAN/PPPoE 流量
  被错误绑定到 PPE；现有 `meta l4proto { tcp, udp }` firewall4 规则不受影响。

### LuCI 与 Mesh

- `luci-app-airoha` 统一 NPU 与 FlowSense 页面，状态和端口拓扑按设备树
  生成，补充 CPU governor/max_freq 持久化、刷新时间、暗色主题和中英文翻译。
- `luci-app-mesh-conf` 增加 DAWN 客户端引导、802.11k/v/r 支持和 6 GHz
  频段补丁，并修复同步服务自愈、执行位和 SAE key 被空值覆盖的问题。
- 新栈 `airoha-ponctl`、`airoha-pond`、`luci-app-pon`、ToD PHC 和 EN7581
  PCM-SPI 语音功能仅进入 XG2010G 配置，不随 XR1710G 构建。

### 构建与版本

- 新增 `1710.config` 与 `2010.config` 双配置构建入口，GitHub Actions 可选择
  设备配置，release 名称和文件名会包含对应型号。
- 固件版本改为根据 `CONFIG_TARGET_PROFILE` 自动识别 XR1710G/XG2010G。
- 新增 Gemtek profile 隔离检查，在构建前检查配置，在构建后检查 kernel
  config 和 image manifest，防止 XR1710G 与 XG2010G 包集合互相污染。
- 远程构建脚本支持选择 1710 或 2010 配置，构建失败时会尝试带 `V=s`
  重新编译并保留详细日志。

### 验证

- `git diff --check` 通过。
- XR1710G 和 XG2010G 的 profile 隔离检查均通过。
- 本轮未执行完整固件构建。

关键提交：`4b4ed05f79`、`31eda9dc56`、`4ebc4c2c9b`、`759359070c`、
`b94f6f29b3`。

## 2026-09-14

### 上游同步

- 合并 ImmortalWrt `master` 至 `3e246256ce`。
- 对照 OpenWrt `main` `0d7bfcb7e31e` 复核 Airoha AN7581/AN7583 补丁集。

### Airoha 网络修复

- 移植 OpenWrt `002faeed3c91792a02abdb6f39b1a6b74052e992`：
  `net: airoha: grow the small RX rings`。
- 将强制送 CPU 的 RX ring 4 从 16 个 descriptor 扩大到 128 个，降低 PPPoE
  Discovery、LCP、IPCP、CHAP、DHCPv6 和 LLDP 等突发流量耗尽 RX ring 的风险。
- 将其他小型 RX ring 的默认 descriptor 数从 16 提高到 32，与厂商 SDK 默认值一致。
- 刷新 `310-10`、`916-02`、`920-12`、`920-13` 的补丁上下文，使其适配新的
  `RX_DSCP_NUM()` 定义；未改变这些补丁原有功能。

### 补丁清理

- 删除无消费者的 `303-01` 和 `303-02`。这两项只为未引入的 Airoha PHY
  软件校准系列准备导出符号、共享寄存器头文件和校准等待函数。
- 删除与上游 `221-01` 重复的 `0403` PM Domain Kconfig 修复，保留 `221-01`
  作为 `ARCH_AIROHA` 启用 `AIROHA_CPU_PM_DOMAIN` 的唯一实现。
- 保留 XR1710G 所需的 RTL826x SerDes、AN7581 USXGMII、PCIe 3.0 x2、NPU、
  PPE/flowtable、GPIO、MIB 统计和无 BL31 启动兼容补丁。
- 未引入 OpenWrt 的 `602-04`，因为该补丁仅提供 AN7583 PCIe PHY 驱动，
  XR1710G 的 AN7581 配置未启用该驱动。

### 验证

- 新增 RX ring 补丁与 OpenWrt 官方文件的 Git blob 均为
  `3a21a65022acaba07679f01663678afbccc9b640`。
- `git diff --check` 通过，Airoha 6.18 补丁目录未引入 BOM 或 CRLF。
- 按本次维护要求未执行固件或内核编译。

相关提交：`a6b69e04dc`。

## 2026-09-08

- 为 ucode 增加 `msleep`，并替换原有 `uloop.sleep` 调用，避免不必要的事件循环阻塞。

相关提交：`4974641d84`。

## 2026-09-07

- 新增 `scripts/set-build-version.sh`，在构建配置中写入日期、仓库提交和上游提交信息。
- 调整 Airoha NPU 与 FlowSense 页面：统一 VLAN 标签卸载、PPPoE 透传卸载文案，
  增加设备模式检测，并限制路由模式下不适用的桥接卸载操作。
- 移除 NPU 页面中的超频功能。
- 新增并完善 `luci-app-airoha-factory`，支持原厂序列号、MAC/BSSID 查看与修改，
  修复 MTD 分区识别、RPC 脚本权限和表单交互问题。
- 修复 MT7996 电源同步事件解析和 EEPROM 发射功率处理。
- 更新 RTL826x SerDes 与 Linux 6.18.44 相关补丁上下文。

对应版本标签：`20260907-ea01178178`。

## 2026-08-31

- 修复 XR1710G 的 AN7581 USXGMII 速率适配、RX 校准和可选 TX FIR 参数。
- 恢复并稳定 RTL826x 主机侧 SerDes 配置，改善 10G PHY 与 AN7581 PCS 的协商。
- 修复 Airoha MIB 统计丢失、AN7581 GPIO mux 和桥接本地流量的 PPE 分类。
- 完善 VLAN ingress、桥接 L2 fallback、DHCP 客户端标识和镜像内 `px5g` 支持。

对应版本标签：`20260831-131ef84fe9`。

## 2026-08-20

- 合并 YYH XR1710G Linux 6.18 集成，统一 AN7581/AN7583 内核补丁基线。
- 清理已进入 Linux 6.18.44 基线的回移补丁，并刷新仍需保留的 Airoha 补丁上下文。
- 保留 XR1710G 设备树、PCIe 3.0 x2、NPU/Wi-Fi 卸载、SOE/XFRM 和本地 LuCI 定制。
- 修复上游合并后自定义固件版本元数据被覆盖的问题。

对应版本标签：`20260820-a60889b870`。
