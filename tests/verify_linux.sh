#!/usr/bin/env bash
# Optional live checks. No stress workload. Run from the repository root.
set -euo pipefail
export LC_ALL=C
test "$(id -u)" != 0 || { echo "Run as an ordinary user" >&2; exit 1; }
d=$(mktemp -d)
trap 'chmod 700 "$d/deny" 2>/dev/null || true; rm -rf -- "$d"' EXIT
exe=$PWD/resource_monitor
cd "$d"
mkdir logs
date -Is
echo "Reference window"
head -1 /proc/stat
top -b -d 1 -n 2 | awk '/^%Cpu/ {print} /^ *PID / {n=5;next} n>0 {print $1,$8,$9,$12;n--}' &
ref=$!
"$exe" --sort memory --samples 1 --plain
head -1 /proc/stat
free -m
grep -E '^(MemTotal|MemAvailable|SwapTotal|SwapFree):' /proc/meminfo
df -B1 /
df -h /
uptime
cat /proc/uptime
ps aux | awk 'NR<=5 {print $2,$3,$4,$6,$8}'
ps -eo pid,comm,stat,rss --sort=-rss | sed -n '1,6p'
wait "$ref"
date -Is

echo "Error paths and transitions"
printf 'ram_warning=oops\n' > invalid
if "$exe" --config invalid; then exit 1; else echo "invalid=$?"; fi
mkdir deny
chmod 000 deny
printf 'ram_warning=0.01\ndisk_warning=0.01\nswap_warning=0.01\npersistence_samples=1\n' > base
for path in missing/events deny/events; do
    cp base demo.conf
    echo "log_path=$path" >> demo.conf
    "$exe" --samples 2 --config demo.conf --plain > out 2> err
    grep 'Log error' err
    test "$(grep -c 'LOG ERROR' out)" = 2
    grep -q 'Sample 2/2' out
done
cp base demo.conf
echo 'log_path=events' >> demo.conf
strace -o trace -s 80 -e trace=open,openat,read,close,write,sysinfo,statfs,getdents64,pselect6,rt_sigaction,rt_sigprocmask,clock_gettime "$exe" --config demo.conf --samples 2 --plain > out
grep -E 'NORMAL ->|Saved:' out
grep -q 'RAM | NORMAL->WARNING' events
grep -q 'DISK | NORMAL->WARNING' events
grep -E 'SIGINT|SIGTERM|pselect6|"/proc"|"/proc/stat"|"/proc/meminfo"|"/proc/1/stat"|getdents64|statfs|sysinfo|events"|write\([3-9],' trace | cut -c1-155 | sed -n '1,30p'
grep -A3 -m1 '"/proc/stat"' trace | cut -c1-155
grep -A3 -m1 '"events"' trace | cut -c1-155

echo "Ten-interval overhead observation"
"$exe" --plain --samples 10 > data &
monitor=$!
for i in {1..10}; do
    sleep 0.8
    ps -p "$monitor" -o stat=,rss=,time=,pcpu=
    ls "/proc/$monitor/fd" | wc -l
done
wait "$monitor"
test "$(grep -c 'SYSTEM RESOURCE MONITOR' data)" = 10
echo "Live checks passed"
