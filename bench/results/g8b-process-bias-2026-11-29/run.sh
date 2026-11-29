#!/usr/bin/env bash
# G8b repeat-process bias diagnostic (dev protocol, not a release rule).
# usage: run.sh BIN OUT ROTATIONS VARIANT...   variants are defined in variants.sh
# Same power/quiet-start/CPU protocol as release-db0c820-2026-11-28/run.sh; rotates variant order per rotation.
set -euo pipefail
export LC_ALL=C
here=$(dirname "$(realpath "$0")")
bin=$(realpath "$1") out=$(realpath -m "$2") rotations=$3; shift 3
variants=("$@")
source "$here/variants.sh"
mkdir -p "$out"
[[ $(</sys/devices/system/clocksource/clocksource0/current_clocksource) == hpet ]]
quiet="$here/../g2-two-scatter-repeatability-2026-11-21/quiet-start.py"
temp=$(grep -l '^k10temp$' /sys/class/hwmon/hwmon*/name); temp=${temp%/name}/temp1_input
files=(/sys/firmware/acpi/platform_profile /sys/devices/system/cpu/cpufreq/policy*/energy_performance_preference)
original=(); for f in "${files[@]}"; do original+=("$(<"$f")"); done
restore() { for i in "${!files[@]}"; do printf '%s\n' "${original[i]}" > "${files[i]}"; done; }
trap restore EXIT; trap 'exit 130' INT; trap 'exit 143' TERM
for f in "${files[@]}"; do printf 'performance\n' > "$f"; done
sha256sum "$bin" > "$out/bin.sha256"
[[ -s $out/run-order.csv ]] || printf 'run,start,start_tctl_millidegrees,seconds,exit\n' > "$out/run-order.csv"
nv=${#variants[@]}
for ((r = 1; r <= rotations; ++r)); do
    for ((k = 0; k < nv; ++k)); do
        v=${variants[(k + r - 1) % nv]}
        dir=$out/$v-$r; mkdir "$dir"; rc=0
        variant "$v"   # sets cmd_env, cmd_wrap, cmd_args
        printf '%s\n' "env: ${cmd_env[*]}" "wrap: ${cmd_wrap[*]}" "args: ${cmd_args[*]}" > "$dir/cmd.txt"
        taskset -c 0 python3 "$quiet" "$temp" "$dir/quiet-start.csv" > /dev/null
        printf '%s,%s,%s,' "$v-$r" "$(date -Is)" "$(<"$temp")" >> "$out/run-order.csv"
        t0=$EPOCHREALTIME
        env "${cmd_env[@]}" taskset -c 6 "${cmd_wrap[@]}" "$bin" "${cmd_args[@]}" --csv="$dir/results.csv" > "$dir/run.log" 2>&1 &
        pid=$!
        if [[ ${QT_SAMPLE:-} ]]; then  # AnonHugePages/Rss of the bench process every second, from CPU 0
            taskset -c 0 bash -c 'printf "seconds,rss_kb,anon_huge_kb\n"; t0=$EPOCHREALTIME
                while r=$(<"/proc/$1/smaps_rollup") 2>/dev/null; do
                    rss=$(sed -n "s/^Rss: *\([0-9]*\).*/\1/p" <<< "$r"); h=$(sed -n "s/^AnonHugePages: *\([0-9]*\).*/\1/p" <<< "$r")
                    [[ $rss ]] && printf "%.1f,%s,%s\n" "$(bc <<< "$EPOCHREALTIME - $t0")" "$rss" "$h"; sleep 1; done' _ "$pid" > "$dir/thp.csv" &
        fi
        wait "$pid" || rc=$?
        wait
        printf '%.1f,%s\n' "$(bc <<< "$EPOCHREALTIME - $t0")" "$rc" >> "$out/run-order.csv"
    done
done
