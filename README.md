# System Resource Monitor with Intelligent Resource Alerts

CS311 Operating Systems · C11 · Ubuntu Linux

Run `./resource_monitor` for a live dashboard. Press **Ctrl+C**
to exit. Each update shows four resource bars, the visible process count, a
ranked process table, active alerts and event log status.
In WSL these are the Linux environment's readings.
The root filesystem is the Ubuntu volume. Windows C: is mounted separately.

## Build and run

Use Ubuntu with GCC, GNU Make and the C development headers. Git is used for
version control. The optional strace tool shows system calls. On a new
Ubuntu installation, an administrator can install missing tools with
`sudo apt update` followed by `sudo apt install build-essential git python3 procps strace`.
Python 3 drives the integration tests. The live verification script uses
procps and strace. Only the optional controlled workload uses stress-ng.

For a new checkout with private repository access, run these commands in Ubuntu.
Skip this step if you already have the project open.

```bash
git clone https://github.com/jonzib001/OS_System_Resource_Monitor.git
cd OS_System_Resource_Monitor
```

On this Windows setup, open PowerShell in the project folder and run
`wsl -d Ubuntu-24.04`. If already in Ubuntu in your Windows home directory
under /mnt/c/Users, run
`cd "Documents/SEM-5th/CS-311 OS/OS_System_Resource_Monitor"`.
Use `pwd` and `ls` to check that you are in the folder containing Makefile.
Run these commands as an ordinary user in that directory.

```bash
make clean
make
make test
./resource_monitor --help
./resource_monitor
```

## Dashboard controls

| Command | Behavior |
|---|---|
| `./resource_monitor` | Live updates until Ctrl+C, sorted by CPU |
| `./resource_monitor --sort memory` | Rank by resident memory, largest first |
| `./resource_monitor --sort cpu --interval 2` | Rank by recent CPU, waiting two seconds between updates |
| `./resource_monitor --no-color` | Redraw in place without colors |
| `./resource_monitor --samples 3 --plain` | Print three updates without terminal controls, then exit |
| `./resource_monitor --config config/thresholds.conf --samples 1` | Validate the selected file and display one update |

Options can be combined. Use each once. Invalid options, invalid values and
configuration errors return a nonzero exit status. A live terminal shows a
warm-up message while collecting the baseline. Only subsequent updates count.
Use a terminal around 80 columns by 24 rows or larger for the default five
rows. Large top counts may scroll. Reduce `top_count` or use `--plain` for
small screens. Displayed filesystem and log paths are shortened when long.

Redirected stdout, pipes, `--plain` and missing, dumb or unknown TERM values
select sequential text. With a live terminal, `--no-color` or the NO_COLOR
environment variable disables colored text while keeping in-place refresh.
The program leaves terminal input settings and the cursor visibility unchanged.
The number after Saved counts successful event writes during this run.
A LOG ERROR stays visible if an event could not be saved.

Actual summary excerpt from Ubuntu WSL on 2026-12-19

```text
 SYSTEM RESOURCE MONITOR    |    CS311    |    Sample 1/1
 Refresh: 1s   Uptime: 0d 01:08:28   Visible PIDs: 30 (readable)
 Filesystem: /

 CPU   [--------------------]   0.50%   All logical CPUs
 RAM   [#-------------------]   6.07%   478.4 / 7880.5 MiB used
 DISK  [--------------------]   1.02%   2.42 GiB used, 235.69 GiB avail
 SWAP  [--------------------]   0.00%   0.0 / 2048.0 MiB used
```

Each bar cell represents five percentage points rounded to the nearest cell.
The numerical label keeps small changes visible. An unavailable measurement
shows N/A. Disabled swap is labelled separately.

Make asks GCC to compile [src/main.c](src/main.c) into `build/main.o`,
then link it with the other modules into `resource_monitor`. Each `.d` file tells Make which headers
the source uses. A header declares interfaces that source files can share.
`include/` contains the module interfaces. `./` tells the shell to run the
executable in the current directory. `make clean` removes the executable,
tests, objects and dependency files, then removes the build directory if empty.
It leaves `logs/` alone.

## How the sample works

The program uses existing Linux interfaces as an ordinary user.
Failed or inconsistent readings show `N/A`. Each metric is checked separately.

| Module | Source and calculation |
|---|---|
| [utils](src/utils.c) | Open a file, read until EOF, retry interrupted reads and close the descriptor. Reject truncated text. The limits including the final NUL are 1 MiB for stat and 64 KiB for meminfo. |
| [cpu](src/cpu.c) | Compare successive aggregate lines from `/proc/stat` across the configured interval. Sum changes in user, nice, system, idle, iowait, irq, softirq and steal. Usage is 100 × (total change − idle change − iowait change) / total change. Steal counts as busy. Guest time is already included. |
| [memory](src/memory.c) | Find named fields in `/proc/meminfo`. Linux kB here means KiB. Used RAM = total − available, including reclaimable memory in the available estimate. Used swap = total − free. Divide used by total and multiply by 100. A zero swap total displays Disabled / N/A. |
| [disk](src/disk.c) | `statvfs()` returns block counts for the selected path (default `/`). Multiply by f_frsize (fallback f_bsize) for bytes. Used = total − free. Usage = 100 × used / (used + available). Reserved free blocks can reduce available space. This measures capacity, not I/O speed. |
| [system_info](src/system_info.c) | `sysinfo()` supplies Linux uptime in seconds. Display days and HH:MM:SS. |

CPU is a machine-wide percentage from 0 to 100. A missing baseline, a decreasing
counter or zero elapsed ticks makes that interval unavailable. The remaining
resources are read just after the second CPU snapshot. Collection takes a
little extra time. The interval is the requested sleep between updates.

The [main loop](src/main.c) uses `pselect()` with a timeout and no file
descriptors to sleep. Blocking SIGINT and SIGTERM briefly before the wait
avoids missing a stop request between the flag check and the sleep. The
handler installed by `sigaction()` only sets a `volatile sig_atomic_t` flag.
SA_RESTART lets interrupted terminal writes resume. The timed wait still
wakes on a stop signal. The renderer buffers each live frame, then flushes
stdout. The loop handles cleanup in normal code. The display and log use the same
sample. See the [architecture](docs/architecture.md) and
[control flow](docs/flowchart.md) diagrams.

## Reading the process table

By default the table lists up to five
PIDs with their name, state, recent CPU percentage, resident memory (MiB)
and share of total RAM. During idle periods several processes can tie at 0%.
The lower PID wins ties. Unavailable readings sort last.

[scan_processes](src/process.c) enumerates numeric entries with
`opendir`, `readdir` and `closedir`. **Visible PIDs** counts successfully
parsed records in the current scan. Hidden, inaccessible, vanished or malformed
records are skipped. This count can change during a scan and excludes individual
threads within a process. A failed directory scan displays N/A.

Each read of `/proc/PID/stat` provides all fields together. The parser finds
the final closing parenthesis of the name before reading the state and
numeric fields. Nonprinting bytes become question marks. Names display up to
20 characters. State codes include R (running or runnable), S (interruptible
sleep), D (uninterruptible sleep), T (stopped), t (tracing stop) and
Z (exited, waiting for the parent to collect its status).

**CPU.** Match PID and start time (field 22) because Linux reuses PIDs.
Fields 14 and 15 count time in user and kernel mode. Each record gets a
monotonic timestamp so clock corrections do not affect elapsed time.

```text
CPU % = 100 × (change in user ticks + change in kernel ticks)
            / (ticks per second × elapsed seconds)
```

The tick rate comes from `sysconf(_SC_CLK_TCK)`. One fully occupied logical
CPU means 100% for a process. Two busy threads on separate CPUs can reach
200%. System CPU uses the whole machine as its denominator. New or reused
PIDs, invalid timing and regressing counters show N/A for CPU. Compare with
the second update of `top -b -d 1 -n 2`. The CPU column in `ps` generally
averages usage over the process lifetime.

**Memory.** Multiply RSS pages (field 24) by `sysconf(_SC_PAGESIZE)` to get
bytes. RAM % = 100 × RSS bytes / (MemTotal in KiB × 1024). RSS estimates
physical residency and can include shared pages. Adding all rows would
double-count some memory. Compare with `ps -eo pid,comm,stat,rss --sort=-rss | head`
whose RSS is in KiB. Linux accounting sources can differ slightly.

The [snapshot](include/process.h) owns a dynamically grown array, limited to
1,048,576 records. PID order supports binary search. Both rankings use pointers
into the same array. Only the leader of the other sort is needed for alerts. Each current snapshot
becomes the next baseline. The previous array is released after calculating
rates and the last array is released before normal exit.

## Persistent resource alerts

Run from the project root. [The configuration file](config/thresholds.conf)
contains the defaults. Compiled values apply first. The optional default
file overrides them. `--config FILE` selects a required file in place of
the default file. `--interval N` overrides the selected file in any argument
order. `--samples N` selects 1–100000 updates after the initial baseline
(continuous by default). Use `--samples 1` for a single update. A run shorter than the
persistence setting cannot confirm a new alert.

| Resource | Warning key | Critical key | Event context |
|---|---|---|---|
| CPU | cpu_warning = 80 | cpu_critical = 95 | Highest valid interval CPU process |
| RAM | ram_warning = 80 | ram_critical = 95 | Highest valid RSS process |
| Disk | disk_warning = 85 | disk_critical = 95 | Filesystem path, used and available bytes |
| Swap | swap_warning = 50 | swap_critical = 90 | Used and total KiB |

Use one `key=value` per line. A # begins a comment. Blank lines and surrounding
whitespace are allowed. Thresholds are decimal percentages satisfying
`0 < warning < critical <= 100`. Unknown keys, duplicates, malformed values,
lines over 1023 bytes and invalid ranges stop startup with a diagnostic.

| Setting | Default | Allowed values |
|---|---|---|
| interval_seconds | 1 | Integer 1–3600 |
| persistence_samples | 5 | Integer 1–10000 |
| top_count | 5 | Integer 1–50 per ranking |
| filesystem_path | / | Filesystem path to query |
| log_path | logs/alerts.log | Regular file in an existing writable directory |

Paths may have up to 511 bytes and must exclude control characters, # and
the vertical bar. Relative paths resolve from the working directory.

### How a warning becomes an event

Each resource has independent warning and critical counters. Five consecutive
valid samples at or above 80% CPU trigger WARNING with the defaults. Four
samples followed by 79% produce no event. Five consecutive readings at 95%
or above trigger CRITICAL, including direct entry from NORMAL. Continued
high usage keeps the state visible without duplicate log entries.

A critical reading falling into the warning band immediately downgrades to
WARNING. A reading below warning returns to NORMAL immediately. Missing data
resets both counters and marks an existing alert unverified until a valid
reading arrives. Disabled swap is excluded. State starts fresh on each run.
Persistence counts samples, so the elapsed time depends on the interval and
collection overhead. These rules are deterministic. A top process is a
possible contributor, not proof of the cause.

[The logger](src/alerts.c) appends local time with UTC offset, resource,
old and new state, usage, both thresholds, configured persistence and context.
Process names are sanitized. A missing leader is recorded as unavailable.
The program requests mode 0600 for new logs. Windows-mounted WSL directories
may apply Windows permissions. Use a private Linux directory for sensitive logs.
Logging failures go to stderr. Monitoring continues and failed events are
not retried. To inspect an existing log, run `tail -n 10 logs/alerts.log`.
No log is created until a transition occurs.

### Tests and safe demonstration

`make test` runs eight C test programs, including a live filesystem check,
a short-lived child process and temporary configuration and log fixtures.
Run `make integration` for the separate Linux terminal tests (Python 3
standard library, roughly 20–30 seconds). The monitor itself is entirely C.
These targets do not start stress-ng. See [Phase 5 evidence](tests/test_results.md#phase-5-test-evidence).

For a low-impact demo in Ubuntu, use a temporary
RAM warning threshold below observed usage and keep the normal file intact.

```bash
demo=$(mktemp -d)
printf 'ram_warning=0.01\nlog_path=%s/events.log\n' "$demo" > "$demo/demo.conf"
./resource_monitor --config "$demo/demo.conf" --samples 6
cat "$demo/events.log"
```

The [Phase 4 evidence](tests/test_results.md#phase-4-test-evidence) includes
the separately approved one-worker CPU warning and recovery demonstration.
See the
[acceptance checks](tests/test_results.md) and [progress tracker](PROJECT_PROGRESS.md).

## Architecture and repository layout

The single loop in `src/main.c` waits between snapshots. Collectors read Linux
counters. The process module ranks tasks, the alert module tracks sustained
usage independently for each resource, and the dashboard renders the results.
Only severity changes generate log entries. See the [architecture](docs/architecture.png)
and [control flow](docs/flowchart.png).

| Location | Contents |
|---|---|
| Makefile, src/, include/ | Build targets, C implementation and public headers |
| config/thresholds.conf, logs/ | Default rules and local runtime events |
| tests/ | C suites, terminal tests, live verification and results |
| docs/ | Design, report, screenshots and presentation notes |
| build/, resource_monitor | Generated objects, tests and executable |

## Verify on Linux

Run as an ordinary user after building. The script uses a temporary directory
and prints live process names. Review the output before sharing it.

```bash
make test && make integration
bash tests/verify_linux.sh
trace=$(mktemp)
strace -o "$trace" -s 0 -e trace=openat,read,close,getdents64,statfs,sysinfo,pselect6,rt_sigaction ./resource_monitor --samples 2 --plain
grep -E '/proc/stat|/proc/meminfo|pselect6|statfs|sysinfo' "$trace"
```

An `open` call in C can appear as `openat` in the trace. Linux directory scans
use `getdents64`. The timeout in `pselect6` shows where the monitor sleeps.
Short-lived or unreadable processes can be missed. Table rows can scroll
on small terminals. High usage and a leading process are clues to investigate,
not proof of a cause. Measurements describe WSL and its selected filesystem.

## Phase 6 review materials

Jazib Shahid, Faseeh Ansary and Hamza Ali are the project team.
See the [PDF report](docs/Project_Report.pdf), [editable source](docs/Project_Report.md),
[dashboard](docs/screenshots/dashboard.png), [screenshot commands](docs/screenshot_guide.md), [demo](docs/demo_script.md),
[viva questions](docs/viva_notes.md) and [test evidence](tests/test_results.md#phase-6-test-evidence).
The [tracker](PROJECT_PROGRESS.md) records publication and submission status.

To regenerate the diagrams and PDF after editing the Markdown, run these
commands from the root in a Python environment with pip. The exporter uses
the report's fixed layout and page separators. Inspect every page after edits.

```bash
python3 -m pip install reportlab pypdfium2 pillow
python3 docs/export_report.py
```

## Proposed registration description

We propose a Linux terminal monitor written in C. It will use the kernel's
`/proc` virtual filesystem and existing Linux interfaces to measure CPU time,
RAM, swap, filesystem capacity, uptime and process activity. Configurable
rules will detect sustained high usage, identify possible CPU or RAM
contributors, and record timestamped warnings and recoveries. The project
will demonstrate how user programs access kernel data about scheduling,
memory management and filesystems.
