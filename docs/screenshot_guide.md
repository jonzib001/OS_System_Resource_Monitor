# Report screenshots in Ubuntu WSL

All eight captures are already in the report. The handout asks for a call-flow
diagram and execution commands. It specifies no minimum screenshot count.
These steps are for an optional fresh recording. Keep all four workload
captures from one run and update the numbers, chart, captions and discussion
if you replace them. Avoid showing personal paths or unrelated processes.

From PowerShell in the repository folder run `wsl -d Ubuntu-24.04`.
If Ubuntu is already open, change to the directory containing the Makefile.
Use a terminal at least 82 columns by 24 rows. Use Win+Shift+S to capture
just the terminal contents. Printed page numbers below exclude the cover.

## Figure 4 · Tests and system calls · page 8

```bash
ls Makefile
make clean && make
trace=$(mktemp)
clear
make -s test
strace -s 0 -o "$trace" \
  -e trace=openat,read,close,getdents64,sysinfo,statfs,pselect6 \
  ./resource_monitor --samples 1 --plain >/dev/null
grep -m1 '"/proc",' "$trace"
grep -m1 getdents64 "$trace"
grep -A3 -m1 '"/proc/stat"' "$trace"
grep -m1 pselect6 "$trace" | cut -c1-75
grep -m1 '"/proc/meminfo"' "$trace"
grep -m1 'sysinfo(' "$trace" | cut -c1-70
grep -m1 'statfs(' "$trace" | cut -c1-70
```

Capture the eight suite results and selected calls together. File descriptors,
counts and values can change. Keep the full trace private.

## Figures 5–7 · Dashboard, warning and recovery · pages 9–10

Use the existing screenshots unless a new load test is approved. These settings
assume four logical CPUs with baseline CPU well below 10%. In a second Ubuntu
terminal, prepare the worker command before starting the monitor.

**Terminal A**

```bash
nproc
./resource_monitor --samples 2 --plain
demo=$(mktemp -d)
printf 'cpu_warning=10\nlog_path=%s/events.log\n' "$demo" > "$demo/demo.conf"
./resource_monitor --config "$demo/demo.conf"
```

Capture one normal frame with zero events saved. Leave the monitor running.

**Terminal B** (one approved worker only)

```bash
stress-ng --cpu 1 --timeout 15s
```

Capture the WARNING frame in A after five consecutive qualifying samples.
Include CPU usage, the top process, alert and saved count. Once the worker
exits, capture the recovery transition in A immediately. If it scrolls past,
use the event log as evidence. Press Ctrl+C in A after recovery.

## Figure 8 · Evidence of both transitions · page 10

In the same Terminal A session run the following commands.

```bash
clear
cat "$demo/demo.conf"
cat "$demo/events.log"
wc -l "$demo/events.log"
```

Capture the temporary threshold and both timestamps. Terminal B contains
the worker's completion line. To collect it in the same window instead,
use the single-terminal sequence on printed page 14. That procedure is an
alternative to the two-terminal run. No second workload is necessary.
The original run used 23 finite updates and a relative log path in a
temporary directory. Live mode here gives more time for manual capture.

## Figures 9–11 · Student WSL session · page 15

The three supplied screenshots show a separate run without the CPU worker.
The normal dashboard is complete. The test and trace excerpts omit the
shell prompts and personal paths. To reproduce these views, run the commands
below from the project root. Press Ctrl+C after a few live updates.

```bash
./resource_monitor
make test
strace -e trace=openat,read,close,sysinfo,statfs ./resource_monitor --samples 1 --plain
```

The final screenshot shows the exit status. For individual system calls
see Figure 4. No additional workload is needed for these three views.
