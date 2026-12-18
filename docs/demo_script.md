# CS311 demonstration · 6 minutes

## Prepare before the viva

Use Ubuntu WSL as an ordinary user. Open two terminals in the project root.
Choose at least 80 columns and 24 rows. Run `pwd` and `ls Makefile` in both.
Check `command -v gcc make strace stress-ng` before the session. The monitor
does not need a network connection once the repository and tools are present.
Have [the report](Project_Report.pdf), [architecture](architecture.png),
[flowchart](flowchart.png) and [test record](../tests/test_results.md) open.

Use the CPU workload only with approval on a development machine. Before
presenting, check `nproc` and baseline CPU. The recorded WSL machine had four
logical CPUs. One worker used roughly a quarter of aggregate capacity. If a
10% threshold is unsuitable, choose a value above the baseline and below the
observed controlled usage. Do not change the tracked defaults.

## 0:00–0:40 · Problem

“A short spike and a sustained overload can produce the same instantaneous
reading. Our program compares samples, shows the highest recent consumers
and records when a sustained condition begins or ends.”

Show the diagram. Trace one path from main through read_cpu and read_text
to procfs, then back through cpu_usage to the dashboard. Explain the Linux
user/kernel boundary and that no custom syscall was added.

## 0:40–1:25 · Rebuild and test

```bash
make clean && make && make test
```

Explain separate compilation and the eight C tests. Open
[the CPU fixture](../tests/test_cpu.c). Walk through 100 elapsed ticks,
20 idle-like ticks and 80% busy. The synthetic values belong to a test.

## 1:25–2:25 · Show live data

```bash
./resource_monitor
```

Wait for three updates. Point out the aggregate scale, RAM availability,
swap status, root capacity, uptime, visible PIDs and top CPU process.
Press Ctrl+C. Show memory sorting with a finite run.

```bash
./resource_monitor --sort memory --samples 2 --plain
```

Explain that RSS includes shared pages and the sort key never determines
which leader goes into a CPU event.

## 2:25–4:05 · Demonstrate the distinctive function

In terminal A create a new private directory for the event log. Keep this
shell open so the variable remains available after the run.

```bash
demo=$(mktemp -d)
printf 'cpu_warning=10\nlog_path=%s/events.log\n' "$demo" > "$demo/demo.conf"
cat "$demo/demo.conf"
./resource_monitor --config "$demo/demo.conf" --sort memory
```

In terminal B, after three normal updates and with workload approval, run once.

```bash
stress-ng --cpu 1 --timeout 15s
```

Return to A. Read the actual numbers. Point out the pending count, the
fifth high sample, the CPU leader and the saved event count. Let the worker
exit naturally. Wait for a reading below warning. Press Ctrl+C after
recovery, then inspect the log in A.

```bash
cat "$demo/events.log"
wc -l "$demo/events.log"
```

A single sustained warning and recovery produce two lines. Other transitions
can produce additional lines. Explain any differences. The Phase 6 rehearsal
used 23 finite updates with CPU sorting and produced exactly two entries.
Phase 5 separately verified independent attribution under memory sorting.

**Backup.** If the environment cannot support the experiment, explicitly
identify these as earlier captures. Show [baseline](screenshots/dashboard.png),
[warning](screenshots/warning.png), [recovery](screenshots/recovery.png)
and [log](screenshots/events.png). The warning used a 10% demonstration
threshold. The normal CPU setting is 80%. Never exhaust RAM or fill storage.

## 4:05–5:10 · Show the system calls

```bash
trace=$(mktemp)
strace -s 0 -o "$trace" \
  -e trace=openat,read,close,getdents64,statfs,sysinfo,pselect6,rt_sigaction \
  ./resource_monitor --samples 2 --plain >/dev/null
grep -A3 -m1 '"/proc/stat"' "$trace"
grep -E 'pselect6|getdents64|statfs|sysinfo' "$trace" | head -8
```

Follow the returned descriptor through read and close. Explain why the trace
can show openat, getdents64 and statfs. The timeout shows that the program
waits between updates. Use [recorded evidence](screenshots/checks.png)
if tracing is restricted. Keep raw traces out of Git.

## 5:10–6:00 · Close and invite questions

Show the alert transition code, tests and README. Explain one real bug:
Ctrl+C once interrupted an output write. Frame buffering and SA_RESTART
fixed it. The handler only sets a flag and main performs cleanup.

Show the private [repository](https://github.com/jonzib001/OS_System_Resource_Monitor)
only with authorized access. Check that the reviewed report is actually
published before claiming it is available online. Let each member describe
their confirmed work and a limitation. Rehearse the full talk on the
presentation terminal before the viva.
