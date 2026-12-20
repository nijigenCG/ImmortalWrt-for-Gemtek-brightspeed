#!/bin/sh

. /lib/functions.sh
. /lib/functions/system.sh

mode="$1"

steering_flows="$(uci -q get 'network.@globals[0].steering_flows')"
opts=""
case "$steering_flows" in
	''|*[!0-9]*) ;;
	*) [ "$steering_flows" -gt 0 ] && opts="-l $steering_flows" ;;
esac

/usr/libexec/network/packet-steering.uc $opts "$mode"

[ "$mode" != "0" ] || exit 0
case "$(board_name)" in
gemtek,xr1710g|gemtek,xr1710g-ubi) ;;
*) exit 0 ;;
esac

cpu_count=0
for cpu_path in /sys/devices/system/cpu/cpu[0-9]*; do
	[ -d "$cpu_path" ] || continue
	[ "$(cat "$cpu_path/online" 2>/dev/null)" = "0" ] && continue
	cpu_count=$((cpu_count + 1))
done

# Keep CPU0 available for the GIC and Ethernet hard IRQs. Spread the MT7996
# threaded-NAPI workers instead of letting netifd group them onto one CPU.
[ "$cpu_count" -gt 1 ] || exit 0

next_cpu=1
tx_cpu=1
[ "$cpu_count" -gt 2 ] && tx_cpu=2

# Align MT7996 NPU threaded-NAPI workers (MT_RXQ_NPU0=idx 8, MT_RXQ_NPU1=idx 9
# in numeric TID creation order) onto the same CPUs as their GICv3 hard IRQs
# (mt76-npu.0 -> CPU2, mt76-npu.1 -> CPU3) to eliminate cross-core IPI1 wakeups.
npu0_irq=$(awk '$NF == "mt76-npu.0" {gsub(":", "", $1); print $1; exit}' /proc/interrupts)
npu1_irq=$(awk '$NF == "mt76-npu.1" {gsub(":", "", $1); print $1; exit}' /proc/interrupts)
align_npu=0
if [ "$cpu_count" -ge 4 ] && [ -n "$npu0_irq" ] && [ -n "$npu1_irq" ]; then
	[ -w "/proc/irq/$npu0_irq/smp_affinity" ] && echo 4 > "/proc/irq/$npu0_irq/smp_affinity" 2>/dev/null
	[ -w "/proc/irq/$npu1_irq/smp_affinity" ] && echo 8 > "/proc/irq/$npu1_irq/smp_affinity" 2>/dev/null
	align_npu=1
fi

napi_tids=""
napi_count=0
for comm in /proc/[0-9]*/task/[0-9]*/comm; do
	[ -r "$comm" ] || continue
	read -r name < "$comm"
	task="${comm%/comm}"
	tid="${task##*/}"
	case "$name" in
		napi/phy*)
			napi_tids="${napi_tids}${tid}
"
			napi_count=$((napi_count + 1))
			;;
		mt76-tx\ phy*)
			taskset -pc "$tx_cpu" "$tid" >/dev/null 2>&1
			;;
	esac
done

idx=0
for tid in $(printf '%s' "$napi_tids" | sort -n); do
	if [ "$align_npu" = "1" ] && [ "$napi_count" -eq 16 ]; then
		if [ "$idx" -eq 8 ]; then
			taskset -pc 2 "$tid" >/dev/null 2>&1
			idx=$((idx + 1))
			continue
		elif [ "$idx" -eq 9 ]; then
			taskset -pc 3 "$tid" >/dev/null 2>&1
			idx=$((idx + 1))
			continue
		fi
	fi
	taskset -pc "$next_cpu" "$tid" >/dev/null 2>&1
	next_cpu=$((next_cpu + 1))
	[ "$next_cpu" -lt "$cpu_count" ] || next_cpu=1
	idx=$((idx + 1))
done
