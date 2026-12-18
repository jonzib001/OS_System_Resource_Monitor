# System Resource Monitor
## with Intelligent Resource Alerts

Ghulam Ishaq Khan Institute of Engineering Sciences and Technology

Faculty of Computer Science and Engineering

CS311 Operating Systems | Semester project | 19 December 2026

| Team member | Student ID |
|---|---|
| Jazib Shahid | 2024251 |
| Faseeh Ansary | 2024172 |
| Hamza Ali | 2024203 |

Instructor: Miss Safia Baloch

https://github.com/jonzib001/OS_System_Resource_Monitor

---

## Introduction and Problem Statement

### What does a CPU spike mean?

A high CPU reading can mean an application is starting, a calculation is finishing, or a process is competing for resources over many seconds. A single percentage cannot distinguish those cases. The question our monitor answers is whether a resource stays above its limit and which process was using the most CPU or memory when that happened.

### Approach and main result

This C11 application runs in Linux user space. It reads kernel accounting data, compares snapshots and displays CPU, RAM, swap, filesystem capacity and process rankings. A separate rule for each resource counts consecutive high readings and records changes of severity. A missing measurement breaks a pending streak while preserving an existing warning as unverified.

In a four-CPU Ubuntu WSL experiment, one CPU worker crossed a temporary 10% system threshold. The monitor warned at 23.93% on update 8 and recovered at 2.52% on update 19. It wrote two events across 23 updates. The worker was the highest CPU consumer at the warning. Pages 9 and 10 show the recorded run.

![Figure 1. Three observed CPU readings from the same run. The dashed line marks the temporary 10% warning level.](cpu_readings.png)

### Why the process and system percentages differ

At the warning, stress-ng-cpu showed 101.87% while the system showed 23.93%. Both readings describe the same workload. The process scale gives one logical CPU a value of 100%. The system scale spreads that work across all four CPUs. A worker keeping one CPU busy therefore accounts for roughly one quarter of the machine.

### Scope

The monitor observes Linux scheduling and memory accounting. It never changes scheduling policy, kills processes or patches the kernel. In WSL the observed system is the Linux environment. The default filesystem is Ubuntu's root volume.

---

## System architecture

The operating system maintains the counters. The application reads them through existing Linux interfaces and calculates percentages in user space. The dashboard and the alert engine use the same sample.

![Figure 2. Calls cross the user/kernel boundary through Linux interfaces.](architecture.png)

### Module responsibilities

| Source | Responsibility |
|---|---|
| config.c and main.c | Validate settings, install handlers, coordinate snapshots and release resources. |
| utils.c, cpu.c and memory.c | Read bounded text, validate fields and compute system usage. |
| disk.c and system_info.c | Query filesystem capacity and kernel uptime. |
| process.c | Scan numeric entries, match process lifetimes and select leaders. |
| alerts.c and dashboard.c | Evaluate state, append changes and present the resulting view. |

A system call transfers control to kernel code to request a service. The calling process can continue afterward. Entering the kernel does not by itself imply a scheduler switch to another process.

---

## Program execution flow

### From command line to shutdown

![Figure 3. The first snapshot establishes a baseline. Only completed intervals count as updates.](flowchart.png)

### A responsive wait

The loop waits with pselect and a timeout. The signal mask prevents a stop request from falling into the gap between checking the flag and sleeping. During the wait, Linux can schedule other tasks. The refresh setting controls the wait duration. Scanning, logging and drawing add a little time.

### Shutdown and ownership

SIGINT or SIGTERM makes request_stop set a volatile sig_atomic_t flag. The handler performs no printing or allocation. The main loop frees the last process array and returns. SA_RESTART and a buffered frame prevent interrupted display writes from turning an ordinary Ctrl+C into an output failure.

---

## Measuring system resources

### Aggregate CPU

The first line of /proc/stat contains cumulative ticks across logical CPUs. The parser uses user, nice, system, idle, iowait, irq, softirq and steal. Guest time already appears in user and nice. Adding the guest fields again would inflate the total. This implementation treats I/O wait as idle-like and steal as busy.

```text
total change = sum of the eight individual counter changes
idle change  = change in idle + change in iowait
CPU %        = 100 x (total change - idle change) / total change
```

An illustrative test adds 100 ticks, of which 20 are idle-like. The other 80 give 80% utilization. A missing baseline, counter regression, overflow or zero total change gives N/A. This avoids reporting a fabricated zero.

### RAM and swap

The parser locates named fields in /proc/meminfo. A field labelled kB here represents 1,024 bytes. MemAvailable estimates space usable by new applications, including memory that Linux may reclaim from caches.

| Reading | Calculation and validity rule |
|---|---|
| Used RAM | MemTotal minus MemAvailable. Missing availability makes RAM unavailable. |
| Used swap | SwapTotal minus SwapFree. A zero total disables the metric and alert. |
| Utilization | 100 times used divided by total. Reject impossible values before subtraction. |

Virtual memory gives each process an address space. Swap is one possible backing store for pages displaced from physical memory. An enabled swap area can be entirely unused.

### Filesystem capacity and uptime

statvfs returns block counts. The code multiplies them by f_frsize, falling back to f_bsize if necessary. Used blocks equal total minus all free blocks. Some free space can be reserved, so the denominator for ordinary users is used plus available. This measures capacity, not disk throughput.

```text
Disk % = 100 x used bytes / (used bytes + available bytes)
```

sysinfo supplies whole seconds of Linux uptime. The dashboard divides them into days, hours, minutes and seconds. The process count comes from readable PID records in the current scan.

---

## Process identity and ranking

### One record per readable PID

scan_processes opens /proc and examines positive numeric names. It reads one stat file per PID, avoiding separate reads for CPU and RSS that could span two lifetimes. A process may disappear before its file opens. A missing, inaccessible or malformed record is skipped. A failed scan displays N/A.

| stat field | Meaning and use |
|---|---|
| 1, 2 and 3 | PID, parenthesized name and state. The final closing parenthesis delimits a name that may itself contain spaces or parentheses. |
| 14 and 15 | User and kernel CPU ticks charged to the process. |
| 22 | Start time in ticks since boot. Match this with PID to detect reuse. |
| 24 | Resident pages. Multiply by the runtime page size to obtain RSS bytes. |

R means running or runnable. S and D indicate interruptible and uninterruptible sleep. T is stopped, t is a tracing stop and Z is an exited process whose parent has yet to collect its status.

### Comparing two lifetimes safely

measure_processes searches the prior PID-sorted array. A new PID or a different start time has no usable CPU history. For a valid match it subtracts ticks separately, then divides by actual elapsed time from CLOCK_MONOTONIC. The OS supplies the tick rate and page size through sysconf.

```text
CPU % = 100 x (delta user + delta kernel) / (tick rate x elapsed s)
RAM % = 100 x RSS bytes / (MemTotal in KiB x 1024)
```

At 100 ticks per second, 100 ticks in half a second represent 200% on the one-logical-CPU scale. This synthetic test models parallel execution. Aggregate CPU instead uses the capacity of the whole machine.

### Ownership and sorting

ProcessSnapshot owns a dynamically grown array. The dashboard borrows pointers to the top rows. Invalid values sort last and smaller PIDs break ties. The other ranking supplies a separate leader for alerts. RSS counts resident pages, which can include shared memory. Summing rows can double-count physical pages.

---

## Unique Function of the Monitor

A process that starts briefly can push CPU usage above a limit. Should that create a warning? The monitor waits for sustained usage, then records the transition and the leading process. Each resource has its own counters, so a high RAM reading cannot extend a CPU streak.

| Resource | Warning | Critical | Context stored on a change |
|---|---|---|---|
| CPU | 80% | 95% | Highest valid recent CPU process |
| RAM | 80% | 95% | Highest valid RSS process |
| Disk | 85% | 95% | Path, used and available bytes |
| Swap | 50% | 90% | Used and total KiB |

### One state machine per resource

update_alert keeps separate warning and critical counts. Each qualifying sample increments its count up to the persistence limit. Equality counts. A sample below a threshold resets the corresponding count. The default is five consecutive valid samples.

| Starting state | Observation | Result |
|---|---|---|
| NORMAL | Four readings at 80% CPU, then 79% | No event |
| NORMAL | Fifth consecutive warning-level CPU reading | WARNING |
| NORMAL or WARNING | Five consecutive critical readings | CRITICAL |
| CRITICAL | Valid reading in the warning band | WARNING immediately |
| Either active level | Valid reading below warning | NORMAL immediately |
| Any state | Missing sample | Clear streaks, retain severity as unverified |

### What gets logged

evaluate_alerts compares the old and new levels. Unchanged severity never appends another event. After a recovery a new sustained event can trigger again. The logger writes local time with UTC offset, usage, thresholds, persistence and sanitized context. It omits command lines.

The current top process is a possible contributor. Disk capacity and global swap usage have no single PID attribution here. A failed write leaves the alert visible and marks the display with a log error. The failed record is not retried.

---

## System calls in a real run

![Figure 4. Eight C test suites and selected trace lines in Xterm. Long trace arguments are abbreviated.](screenshots/checks.png)

### From C calls to kernel operations

| C interface | Observed operation | What the result means |
|---|---|---|
| open, read, close | openat, read, close | Descriptor 3, then 1,269 bytes, EOF and successful close. |
| opendir, readdir | openat, getdents64 | Linux supplied a batch of directory entries for scanning. |
| sigaction, pselect | rt_sigaction, pselect6 | Handler registration and a timed wait returning zero on timeout. |
| statvfs, sysinfo | statfs, sysinfo | Filesystem block counts and kernel uptime. |
| open, write, close | openat, write, close | Separate low-threshold run appended 165 RAM bytes and 171 disk bytes. |

### Reading the trace

A file descriptor is a process-local integer handle. A negative result signals failure. A positive read can still be short, so read_text loops until EOF or its limit. The logger uses O_APPEND and retries interrupted or partial writes. A library API may use a differently named kernel operation. clock_gettime can use the vDSO and may leave no syscall line.

---

## Detecting Sustained CPU Load

![Figure 5. Update 2 of 23. Aggregate CPU was 0.50% and no events had been saved.](screenshots/dashboard.png)

![Figure 6. Update 8. The fifth qualifying sample raised WARNING and identified stress-ng-cpu.](screenshots/warning.png)

One controlled worker ran on a four-CPU WSL system. A temporary configuration lowered the CPU warning to 10% and kept five-sample persistence. At entry the machine-wide figure was 23.93%. The worker's 101.87% is close to one logical CPU on the process scale. Sampling and tick accounting can shift short-window rates.

---

## Recovery and Event History

![Figure 7. Update 19. Aggregate CPU fell to 2.52%. The alert returned to NORMAL.](screenshots/recovery.png)

![Figure 8. Temporary settings, the two event records and successful worker completion.](screenshots/events.png)

The warning was recorded at 02:32:38 PKT and recovery at 02:32:49. The intervening warning frames did not add duplicates. The leader at recovery is the current snapshot's leader. It does not identify a cause of the earlier load. These are actual Xterm captures from Ubuntu WSL on 19 December 2026.

---

## Live comparisons and overhead

### Reference window

The 02:31:58 to 02:31:59 PKT check ran the monitor and top over nearby one-second intervals. The shell then read kernel counters and reference utilities. The readings represent different instants. Identical results cannot be assumed for a live system.

| Metric | Monitor | Reference and interpretation |
|---|---|---|
| Aggregate CPU | 0.00% | Second top update gave 1.1% busy after subtracting idle and I/O wait. The wider shell window had 5 busy ticks out of 408, or 1.23%. |
| Used RAM | 481.9 MiB | free -m displayed 482 MiB. Available memory changes between reads. |
| Swap | 0 / 2048 MiB | free reported 0 used out of 2048 MiB. Swap was enabled. |
| Filesystem | 1.02% | df -B1 reported 2,610,028,544 used and 253,056,778,240 available bytes. df rounds up to 2%. |
| Uptime | 5,403 s | /proc/uptime gave 5,402.30 s. Difference was under one second. |
| Processes | 38 readable | The five largest RSS entries matched ps in order. PID 1 had 12.57 MiB versus 13,196 KiB in ps. |

A second tool can observe different RSS estimates. Earlier direct reads showed differences between stat and status for the same PID. Use the state letter at the start of ps STAT when comparing with the one-character monitor state. ps CPU generally reflects a lifetime average.

### Cost of observing the system

Ten observations during a ten-update run found the process sleeping each time with five open descriptors. RSS moved from 2,800 to 2,876 and then 2,884 KiB. The last eight observations stayed at 2,884 KiB. A separate terminal test consumed 0.0112 CPU seconds in 3.02 seconds of elapsed time, about 0.37% of one CPU.

These short runs support the expected sleep-based behavior. They do not establish a long-term performance bound. A separate three-update AddressSanitizer and UndefinedBehaviorSanitizer build with leak detection exited without diagnostics.

---

## Acceptance and failure handling

### What was verified

The eight C suites exercise fixed inputs and Linux behavior. Python drives a separate pseudo-terminal test. Only the C program collects the production data. Test IDs align with the master roadmap and the evidence record in tests/test_results.md.

| IDs | Coverage | Outcome |
|---|---|---|
| T01-T03 | CPU arithmetic, resets, zero deltas and live counters | Passed |
| T04-T07 | RAM, disabled swap fixture, disk capacity and uptime | Passed |
| T08-T12 | Process parsing, PID reuse, child exit, ranking and comparisons | Passed |
| T13-T17 | Boundary values, state transitions, independence, configuration and log writes | Passed |
| T18-T19 | Real one-worker warning and recovery with two log records | Passed |
| T20-T22 | Refresh, CLI, sort order, plain output and signals | Passed |
| T23-T25 | Short resource observation, ordinary-user error handling and strace | Passed |
| T26 | Fresh private main clone at cb530ce, build, tests, three samples and rebuild | Passed for code |
| T27 | Report and repository delivery to the instructor | Pending |

### Failure handling and retests

An invalid warning value failed at startup with status 1. A missing log directory and a permission-denied directory each produced a visible error while the monitor completed both requested updates. Neither error hid the warning.

In an earlier terminal test a signal interrupted a write. After buffering and SA_RESTART, the final Phase 6 run passed five Ctrl+C cases and one SIGTERM check. It also checked that terminal settings stayed unchanged.

In the verification script a temporary file originally named config masked the default directory. Renaming it demo.conf allowed the complete rerun. This was a test setup error. The application correctly rejected the invalid path.

---

## Build and run on Ubuntu

### Project repository

https://github.com/jonzib001/OS_System_Resource_Monitor

### Environment and tools

The verified machine ran Ubuntu 24.04 on WSL 2, Linux 6.18.58.1, GCC 13.3.0 and GNU Make 4.3. The target uses C11 with POSIX and Linux interfaces. A fresh private clone requires authorized GitHub access. Execute from the project root.

```bash
# On a new Ubuntu installation, if needed and authorized
sudo apt update
sudo apt install build-essential git python3 procps strace
git clone https://github.com/jonzib001/OS_System_Resource_Monitor.git
cd OS_System_Resource_Monitor
make clean && make
make test
make integration
./resource_monitor --help
./resource_monitor --samples 3 --plain
./resource_monitor --sort memory --interval 2 --samples 2
./resource_monitor --config config/thresholds.conf
```

Press Ctrl+C to end a continuous run. No root privileges are required for the application. Python 3 runs the terminal tests only. The regular build and the eight C suites require no Python packages.

### Control the display

| Option | Effect |
|---|---|
| --sort cpu or --sort memory | Show the highest CPU or resident memory users. CPU is the default. |
| --interval N | Sleep 1 to 3,600 seconds between samples. Default 1. |
| --samples N | Print 1 to 100,000 completed intervals. Default continuous. |
| --plain or --no-color | Sequential text without escapes, or in-place refresh without colored text. |

### Configuration precedence

Compiled defaults apply first. An explicit --config file replaces the optional default file. Command-line interval overrides win. Use one key=value per line. The parser rejects repeated and unknown keys, invalid ranges and warning levels at or above critical. Keep the log directory writable. Use make clean to remove compiled outputs.

---

## Reproduce the demonstration

### See the system-call boundary

Run this bounded trace from the repository root. The filter reflects the implementation on the tested x86-64 system. Keep raw traces private.

```bash
trace=$(mktemp)
strace -o "$trace" -s 0 \
  -e trace=openat,read,close,getdents64,statfs,sysinfo,pselect6,rt_sigaction \
  ./resource_monitor --samples 2 --plain
grep -E '/proc/stat|/proc/meminfo|pselect6|statfs|sysinfo' "$trace"
bash tests/verify_linux.sh
```

The verification script in the Phase 6 package also exercises temporary log paths, including real permission failures. It never starts a CPU load. For the full script use the checkout containing this report.

### Trigger and release one controlled warning

Use only on an approved development machine with stress-ng installed. The following commands assume four logical CPUs and a baseline well below 10%. Use the temporary directory so no real log is overwritten.

```bash
nproc
./resource_monitor --samples 2 --plain
demo=$(mktemp -d)
printf 'cpu_warning=10\nlog_path=%s/events.log\n' "$demo" > "$demo/demo.conf"
./resource_monitor --config "$demo/demo.conf" --samples 23 &
monitor=$!
sleep 3
stress-ng --cpu 1 --timeout 15s >"$demo/worker" 2>&1
wait "$monitor"
cat "$demo/demo.conf" "$demo/events.log" "$demo/worker"
```

For a presentation, use two terminals to separate the worker's messages from the dashboard. Start the worker after the baseline. Observe five high samples, one entry, then recovery when usage drops. Check the actual leader. A different workload can change the order. Never allocate excessive memory or fill a disk to force an alert.

With no workload approval, use the recorded screenshots on pages 9 and 10. A safe alternative is to demonstrate RAM entry with a temporary low threshold. Label the threshold clearly. A low limit changes the rule, while the displayed measurements still come from Linux.

---

## Running the Monitor in Ubuntu WSL

These three captures show the team's own terminal session. The warning and recovery on pages 9 and 10 came from a separate controlled experiment. No CPU workload was started for the checks shown here.

![Figure 9. Sample 4 of ./resource_monitor showed 27 readable processes, 0.25% CPU and 6.19% RAM usage. No alerts were active and the monitor had saved zero events.](screenshots/student-dashboard.png)

![Figure 10. The final lines of make test show all eight C suites passing. The alert suite checks persistence and recovery with controlled inputs.](screenshots/student-tests.png)

![Figure 11. The process table includes strace and the monitor. The last line confirms exit status 0. Figure 4 on page 8 shows the individual kernel calls from an earlier trace.](screenshots/student-trace-exit.png)

---

## Conclusions and references

### What the experiment established

The monitor connects Linux resource accounting to a specific decision. A burst lasting fewer than five samples does not create an alert. Sustained pressure creates one record and a later valid drop creates a recovery. The WSL run demonstrated both events, and the independent tests verified critical entry, downgrade and missing-data behavior.

### Limits and future work

The program is Linux-specific. A scan is sequential, so a short-lived process may be missed. Access restrictions limit visibility. RSS includes shared pages. The selected filesystem represents capacity rather than physical I/O activity. State resets at restart. Missed log records are reported without automatic retry. Very large process tables can scroll. Longer observation and per-core metrics would be useful extensions after submission.

### Project team

Jazib Shahid, Faseeh Ansary and Hamza Ali. Individual responsibilities await confirmation from the team.

### References

[1] Linux kernel documentation. The /proc filesystem, system accounting and memory fields. https://docs.kernel.org/filesystems/proc.html

[2] Linux man-pages. Process stat fields and RSS. https://man7.org/linux/man-pages/man5/proc_pid_stat.5.html

[3] Linux man-pages. Filesystem statistics. https://man7.org/linux/man-pages/man3/statvfs.3.html

[4] Linux man-pages. Waiting with a signal mask and installing a handler. https://man7.org/linux/man-pages/man2/select.2.html and https://man7.org/linux/man-pages/man2/sigaction.2.html

[5] CS311 Operating Systems Project, Fall 2025. Project Instructions, p. 1. Report requirements and submission format.

[6] System Resource Monitor. Source revision cb530ce and tests/test_results.md. https://github.com/jonzib001/OS_System_Resource_Monitor
