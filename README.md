# System Resource Monitor with Intelligent Resource Alerts

CS311 Operating Systems · C11 · Ubuntu Linux

**Phase 4.** The monitor prints ten plain-text updates by default. Each shows
system metrics, visible PIDs, CPU and memory rankings and four alert states.
It appends one event per state change and exits after the requested updates.
In WSL these are the Linux environment's readings.
The root filesystem is the Ubuntu volume. Windows C: is mounted separately.

## Build and run

Use Ubuntu with GCC, GNU Make and the C development headers. Git is used for
version control. The optional strace tool shows system calls. On a new
Ubuntu installation, an administrator can install missing tools with
`sudo apt update` followed by `sudo apt install build-essential git strace`.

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
./resource_monitor --config config/thresholds.conf --interval 2 --samples 6
```

System summary excerpt from Ubuntu WSL on 2026-12-19. Values change between runs.

```text
System Resource Monitor with Intelligent Resource Alerts
CPU (1 s interval)  0.5%
RAM                 5.9%  467.0 / 7880.5 MiB used, 7413.6 MiB available
Swap                0.0%  0.0 / 2048.0 MiB used, 2048.0 MiB free
Filesystem /        1.01%  2.394 / 250.924 GiB used, 235.715 GiB available
Uptime              0d 00:36:47
Visible PIDs        31 (readable records)
Process CPU: 100% = one logical CPU
```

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
| [cpu](src/cpu.c) | Read the aggregate line of `/proc/stat` twice around a one-second sleep. Sum changes in user, nice, system, idle, iowait, irq, softirq and steal. Usage is 100 × (total change − idle change − iowait change) / total change. Steal counts as busy. Guest time is already included. |
| [memory](src/memory.c) | Find named fields in `/proc/meminfo`. Linux kB here means KiB. Used RAM = total − available, including reclaimable memory in the available estimate. Used swap = total − free. Divide used by total and multiply by 100. A zero swap total displays Disabled / N/A. |
| [disk](src/disk.c) | `statvfs("/")` returns block counts. Multiply by f_frsize (fallback f_bsize) for bytes. Used = total − free. Usage = 100 × used / (used + available). Reserved free blocks can reduce available space. This measures capacity, not I/O speed. |
| [system_info](src/system_info.c) | `sysinfo()` supplies Linux uptime in seconds. Display days and HH:MM:SS. |

CPU is a machine-wide percentage from 0 to 100. A missing baseline, a decreasing
counter or zero elapsed ticks makes that interval unavailable. The remaining
resources are read just after the second CPU snapshot. Collection takes a
little extra time. The interval is the requested sleep between updates.

## Reading the two process tables

The example above shows the summary. Below it, each table lists up to five
PIDs with their name, state, recent CPU percentage, resident memory (MiB)
and share of total RAM. During idle periods several processes can tie at 0%.
The lower PID wins ties. Unavailable readings sort last.

[scan_processes](src/process.c) enumerates numeric entries with
`opendir`, `readdir` and `closedir`. **Visible PIDs** counts successfully
parsed records in the second scan. Hidden, inaccessible, vanished or malformed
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
1,048,576 records. PID order supports binary search. Each ranking uses its
own pointers into the same array (five by default). Each current snapshot
becomes the next baseline. The previous array is released after calculating
rates and the last array is released before normal exit.

## Persistent resource alerts

Run from the project root. [The configuration file](config/thresholds.conf)
contains the defaults. Compiled values apply first. The optional default
file overrides them. `--config FILE` selects a required file in place of
the default file. `--interval N` overrides the selected file in any argument
order. `--samples N` selects 1–100000 updates after the initial baseline
(default 10). Use `--samples 1` for a single update. A run shorter than the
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

`make test` runs seven C test programs, including a live filesystem check,
a short-lived child process and temporary configuration and log fixtures.
It never starts stress-ng. For a low-impact demo in Ubuntu, use a temporary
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

## Planned phases

5. Refresh a terminal dashboard and handle Ctrl+C cleanly.
6. Verify results and system calls, finish the report and rehearse the demo.

Each phase ends with tests, documentation and student review before the next
phase begins. Optional enhancements need separate approval. See the
[master roadmap](ROADMAP.md) for acceptance criteria.

## Proposed registration description

We propose a Linux terminal monitor written in C. It will use the kernel's
`/proc` virtual filesystem and existing Linux interfaces to measure CPU time,
RAM, swap, filesystem capacity, uptime and process activity. Configurable
rules will detect sustained high usage, identify possible CPU or RAM
contributors, and record timestamped warnings and recoveries. The project
will demonstrate how user programs access kernel data about scheduling,
memory management and filesystems.
