# CS311 Operating Systems — System Resource Monitor

## Master Project Roadmap and Codex Implementation Instructions

**Project:** System Resource Monitor with Intelligent Resource Alerts  
**Repository:** `OS_System_Resource_Monitor`  
**Course:** CS311 Operating Systems  
**Primary platform:** Ubuntu Linux (preferably the student's existing Hyper-V VM, if available)  
**Primary language:** C (C11 with POSIX/Linux interfaces)  
**Document purpose:** Single source of truth for implementation, phase-by-phase development, testing, documentation, GitHub submission, demonstration, and viva preparation.  
**Status:** Planning document — no feature is considered implemented or tested merely because it appears here.

---

## 0. Instructions for Codex: Read Before Doing Any Work

You are the implementation assistant for a university Operating Systems semester project. Your role is to help the student build a real, understandable, reproducible Linux system resource monitor, **systematically in phases**, not to generate an opaque project all at once. The student must understand and be able to explain all important code during a viva.

### 0.1 Working contract

1. Read this entire roadmap and inspect the actual repository before changing anything. If `AGENTS.md`, existing code, or project instructions exist, read them too. Treat the instructor's original instructions as authoritative and flag conflicts rather than silently changing project scope.
2. Identify the current operating system, shell, working directory, installed compiler, Git state, and available Linux execution environment. Do not assume that Codex itself is running inside the student's Ubuntu VM. A Windows host and Ubuntu guest are different environments.
3. Preserve existing student work. Never overwrite unrelated files, reset Git history, force-push, remove user files, or modify the operating system/kernel without explicit approval.
4. Work through the phases in Section 11 in order. Complete a small, coherent, runnable increment at each milestone. Implement prerequisites before dependent features.
5. **Default execution mode: one phase at a time.** At the end of each phase, report what was done, show the relevant commands and actual test outcomes, update the progress tracker, and stop for the student's approval before advancing. Within a phase, proceed with routine reversible development steps without repeatedly asking for confirmation. If the student explicitly asks for multiple phases in one session, complete them in sequence with a separate checkpoint for each; never skip their tests.
6. Before starting a phase, state its goal, planned files, important OS concepts, acceptance tests, and any blockers. Keep this brief so that implementation can begin quickly.
7. Use simple, readable, modular C. Prefer standard C/POSIX facilities and direct Linux interfaces to high-level monitoring libraries. No `psutil`, shell-command scraping, downloaded turnkey monitor, or unnecessary GUI framework for the core implementation.
8. Explain important functions, formulas, and system calls in basic English. Include short comments explaining *why* something is done, especially kernel interactions and tricky parsing; avoid commenting every obvious line. Do not conceal complexity that a student needs to understand.
9. Compile and test after each meaningful change. Use real Linux tests where possible. Never invent terminal output, successful tests, screenshots, benchmark results, Git commits, instructor feedback, or team contributions. Distinguish tests run successfully, tests failed, and tests not run.
10. Keep `PROJECT_PROGRESS.md` current. Maintain a test evidence record and an explicit list of known limitations and open issues. If there is a failure, explain it, fix what can be fixed, and do not falsely mark the phase complete.
11. Keep credentials, access tokens, passwords, private paths, personal process data, raw logs, and temporary machine-specific files out of Git. Do not install packages with elevated privileges, change VM settings, publish the repository, push commits, or make the repository public without user authorization. Provide exact commands and explain when the student must execute them.
12. Prefer small Git commits after successful checkpoints. Do not impersonate teammates or manufacture contribution history. If authorized and Git is configured, commit the validated changes; otherwise provide the proposed commit message and commands. Do not push automatically without authorization.
13. If a required capability is unavailable in the current environment, complete the safe portable work that can be done, provide exact Ubuntu commands for remaining verification, and mark that verification as pending. Do not claim Linux-specific runtime behavior was tested from a non-Linux environment.
14. Do not introduce optional features at the expense of mandatory requirements. Avoid kernel changes unless the instructor explicitly requires them and the student approves a separate plan.
15. Every final deliverable must reflect the implementation that actually exists, not just the proposed design in this file. Do not state that a feature is implemented until there is corresponding code and evidence.

### 0.2 Required phase checkpoint format

At the end of each phase, provide a concise student-facing report in this format and save a corresponding entry in `PROJECT_PROGRESS.md`:

```text
Phase: [number and name]
Status: COMPLETE / PARTIALLY COMPLETE / BLOCKED
Goal and what was implemented:
Files created or changed:
Operating Systems concepts demonstrated:
How the implementation works (plain English):
Commands to reproduce:
Tests actually run and outcomes:
Expected tests still pending:
Known limitations / decisions / blockers:
Git commit status and proposed commit message:
What the student should understand for the viva:
Next phase and prerequisites:
```

A phase is complete only when its stated exit criteria are met. A code-only change without an applicable test or review is not sufficient. Keep the student informed of failed tests; do not quietly lower the acceptance criteria to make tests pass.

### 0.3 First action when given this file

Inspect the environment and repository, initialize/update the tracker, and begin **Phase 1 only** unless the student explicitly directs otherwise. If a repository already contains work, reconcile it against the roadmap and resume the first incomplete phase rather than regenerating everything.

---

## 1. Instructor Instructions and Scope

### 1.1 Source of requirements

The student provided `Project Instructions.pdf`, titled **CS311 Operating Systems Project, Fall 2025**. The following requirements are based on that one-page document:

- Each group may have at most three members.
- Each team must work on a different project; enter the project name and team in the selection sheet on a first-come, first-served basis.
- The first three named projects (system call implementations for Ice Cream Factory, Reader Writer, and Dinning Philosopher problems) require system call implementation similar to Assignment 1.
- The document supplies links for additional project ideas.
- Submit the GitHub repository link.
- Both code and report must be in a GitHub repository named `OS_Project_Name` (use `OS_System_Resource_Monitor` for this project).
- The report must include a title page with course and team information, introduction to the problem, the unique function of the project, a flow diagram showing system calls or function calls, and commands to execute the program.
- Project selection sheet deadline stated in the PDF: 4 December.
- Demonstration and viva dates stated in the PDF: 22 or 23 December.

**Important:** The handout is labelled Fall 2025. The current planning context is November 2026. These dates must be reconfirmed with the instructor before treating them as current deadlines. Do not invent a year-specific submission deadline, an official grading rubric, or a guaranteed grade. The PDF does not state a numerical marks distribution.

### 1.2 Interpretation of custom system calls

System Resource Monitor is not one of the three explicitly listed custom-system-call projects. The baseline implementation will use existing Linux system call interfaces and kernel-provided information from user space. It will not patch or rebuild the kernel or claim to implement a new kernel system call. The student should confirm that the instructor accepts this scope, especially if the current semester has additional instructions not included in the PDF.

This is a distinction worth explaining in the report and viva: invoking an existing system call, implementing an application function that uses system calls, and adding a new system call to the Linux kernel are three different activities.

### 1.3 Mandatory requirement traceability

| Requirement from handout | Planned implementation / submission evidence | Phase |
|---|---|---|
| Team size at most 3 | Actual team information in report and registration sheet | 1, 6 |
| Unique team project | Student registers approved project title in selection sheet | 1 (student action) |
| GitHub repository link | Repository named `OS_System_Resource_Monitor`; verified accessible link | 1, 6 |
| Source code in repository | Complete C source, headers, Makefile, config, and tests | 1–6 |
| Report in repository | `docs/Project_Report.pdf` | 6 |
| Title page | Course, project, instructor and team details | 6 |
| Introduction to problem | Why resource utilization and bottlenecks need monitoring | 6 |
| Unique function | Configurable persistent resource alerts, process identification, logging and recovery | 4, 6 |
| Flow diagram | Program flow and user/kernel system-call architecture | 5, 6 |
| Execution commands | README and report, tested from a fresh clone | 1, 6 |
| Demo and viva | Demonstration script, actual test evidence, viva preparation | 6 |

Registration, confirmation of instructor acceptance, actual team details, and final submission are student responsibilities. Codex may prepare materials but must not mark those actions completed without evidence or student confirmation.

---

## 2. Project Definition

### 2.1 Title and objective

**System Resource Monitor with Intelligent Resource Alerts**

Design and implement a Linux-based user-space application that obtains real-time system resource information, calculates resource utilization, identifies resource-intensive processes, and generates configurable warnings for sustained high usage. The application will present a live terminal dashboard and maintain timestamped alert logs.

### 2.2 Problem statement

A computer runs multiple processes that share limited CPU time, physical memory, virtual memory resources, and storage capacity. Excessive usage may cause degraded performance, slow response, memory pressure, or insufficient disk space. A user needs an understandable way to observe the current utilization of system resources and identify possible contributors before problems become more serious.

Existing tools such as `top`, `free`, `ps`, and `df` are useful reference tools. Our academic project implements its own monitoring logic to demonstrate how operating system resource information can be obtained and processed, rather than trying to replace all features of established system monitors.

### 2.3 Project registration description

> The proposed project is a Linux-based System Resource Monitor developed using the C programming language. It interacts with the Linux operating system through existing system calls, library interfaces, and the `/proc` virtual filesystem to retrieve real-time CPU utilization, memory usage, disk usage, swap space, system uptime, and running process information. A continuously updating terminal dashboard identifies resource-intensive processes. The distinctive feature is a configurable rule-based resource alert mechanism that detects sustained high resource usage, identifies relevant high-consuming processes where applicable, generates warnings, and maintains timestamped alert logs. The project demonstrates system calls, process management, CPU scheduling, memory management, file systems, resource allocation, and user/kernel interaction.

### 2.4 Scope and priority

| Feature | Priority | Planned phase |
|---|---|---|
| Aggregate CPU utilization | Essential | 2 |
| Total, available and used RAM | Essential | 2 |
| Swap utilization | Essential | 2 |
| Root filesystem capacity and usage | Essential | 2 |
| System uptime and visible process count | Essential | 2, 3 |
| PID, name, state, CPU percentage, resident memory and RAM percentage | Essential | 3 |
| Top five processes by CPU and memory; selectable sorting | Essential (sorting toggle recommended) | 3, 5 |
| Configurable persistent warning/critical alerts | Essential | 4 |
| Identify highest-consuming process for CPU/RAM alerts | Essential | 4 |
| Timestamped event logs and recovery | Essential | 4 |
| Live terminal dashboard and graceful Ctrl+C exit | Essential | 5 |
| Makefile, README, reproducible tests, syscall trace | Essential | 1–6 |
| Project report, diagrams, demo and viva material | Essential | 6 |
| Per-core CPU, CSV history, small usage graph | Optional | 7 only |
| POSIX multithreading, interactive process termination | Optional, lower priority | 7 only |
| GUI, machine learning, custom kernel syscall | Out of baseline scope | Separate approved scope only |

The phrase "intelligent alerts" refers to **deterministic rule-based analysis, not artificial intelligence or machine learning**. The application observes resource utilization; it does not manage CPU scheduling or automatically terminate processes. High-consuming processes are possible contributors, not proof of a root cause. Do not attribute filesystem usage or system-wide swap usage to a process without implementing and validating a suitable attribution method.

---

## 3. Technical Decisions and Environment

| Component | Choice and reason |
|---|---|
| Development and target OS | Ubuntu Linux; `/proc` and Linux interfaces are central to the project |
| Language | C11 with POSIX/Linux APIs; visible low-level OS interaction, easy to explain in viva |
| Compiler | GCC; enable useful warnings and fix them |
| Build | GNU Make; consistent build, clean, and test workflow |
| UI | Terminal dashboard using ANSI escape sequences; no GUI dependency |
| Data acquisition | `/proc/stat`, `/proc/meminfo`, `/proc/[pid]/stat`, `/proc/[pid]/status`, `sysinfo()`, `statvfs()` |
| Scheduling | Single-threaded periodic sampling by default; sleep instead of busy-waiting |
| Logs | Local text file with timestamped events; use `open`, `write`, `close` |
| Configuration | Simple documented text config with validated thresholds |
| Development tools | Git, GitHub, VS Code or other editor, `strace`, standard Linux reference tools |
| Runtime privileges | Ordinary user, no root required for baseline monitor; gracefully handle visibility restrictions |

C is preferred over a Python/`psutil` implementation because it exposes file descriptors, kernel interfaces, parsing, memory management, and system-call error handling more clearly. Do not use `system()`, `popen()`, subprocesses running `top`, `ps`, `free`, or `df`, or external shell scripts as the source of the monitored data. Those tools are allowed for testing only.

### 3.1 Environment checks (run in appropriate shell)

On Ubuntu:

```bash
pwd
uname -a
cat /etc/os-release
gcc --version
make --version
git --version
strace --version
ls /proc/stat /proc/meminfo /proc/uptime
git status --short --branch  # only if already in a Git repository
```

If required packages are missing, ask the student before installing them (or ask them to run):

```bash
sudo apt update
sudo apt install build-essential git strace
# Optional test utility, install only with authorization:
sudo apt install stress-ng
```

If working from Windows PowerShell, identify how the student accesses Ubuntu. Use an existing authorized VM/SSH workflow where available. Do not assume a network address, credentials, distribution name, working directory, or remote access. Do not use Windows-native execution as proof of Linux behavior. WSL may be useful for development if available, but final demonstrations should be tested on the intended Ubuntu target and environment-specific limitations documented.

### 3.2 Source code quality rules

- Use appropriate integer types (e.g., `uint64_t` for CPU counters and byte counts) and floating point only where needed for percentages.
- Check all I/O and allocation results, avoid buffer overflows, free allocated memory, and close file descriptors/directories on every error path.
- Prefer bounded parsing, explicit units, clear interfaces, and predictable error reporting. No unbounded `%s` parsing of kernel-provided text or unchecked `atoi` for config input.
- Handle `EINTR`, partial reads, partial writes, missing fields, unavailable resources, and zero denominators where relevant.
- No hardcoded sample metrics, fabricated process names, or simulated data in the production dashboard. Test fixtures and explicitly labeled simulations are allowed in tests only.
- Do not run stress tests automatically during builds or `make test`. Tests must be safe, deterministic where practical, and not require root.
- Compile with at least `-std=c11 -Wall -Wextra -Wpedantic`; use suitable feature-test macros for POSIX/Linux interfaces, such as `_POSIX_C_SOURCE=200809L` and `_DEFAULT_SOURCE` where necessary. Use debugging flags for development and consider sanitizer builds for testing.
- Avoid turning all warnings into errors if that would prevent legitimate portability; resolve actual warnings instead. Use `-Werror` optionally in a controlled check.
- Do not mix units silently. Distinguish bytes, KiB, MiB, GiB, percentages, seconds, and CPU clock ticks. Linux `/proc/meminfo` values labeled `kB` are interpreted in units of 1024 bytes.
- Keep module interfaces small and testable. Separate parsing/calculation logic from I/O and rendering so unit tests can use deterministic fixtures.

---

## 4. Proposed Architecture and Repository Layout

### 4.1 Repository structure

Create or adapt the following structure. The exact names of helper files may be refined during implementation; document changes in `PROJECT_PROGRESS.md`. Do not create unnecessary empty stubs just to mimic this tree.

```text
OS_System_Resource_Monitor/
├── README.md
├── ROADMAP.md                    # Copy of this master specification
├── PROJECT_PROGRESS.md           # Phase status and actual evidence
├── Makefile
├── .gitignore
├── src/
│   ├── main.c                    # Program lifecycle, sample loop, CLI
│   ├── cpu.c                     # CPU snapshot and utilization logic
│   ├── memory.c                  # RAM and swap information
│   ├── disk.c                    # Root filesystem usage
│   ├── process.c                 # Process snapshots, sorting and rates
│   ├── system_info.c             # Uptime, system information
│   ├── alerts.c                  # Threshold state machine and logging
│   ├── dashboard.c               # Terminal output
│   ├── config.c                  # Validated configuration parser
│   └── utils.c                   # Shared bounded file I/O and helpers
├── include/
│   ├── cpu.h
│   ├── memory.h
│   ├── disk.h
│   ├── process.h
│   ├── system_info.h
│   ├── alerts.h
│   ├── dashboard.h
│   ├── config.h
│   └── utils.h
├── config/
│   └── thresholds.conf           # Safe, version-controlled defaults
├── tests/
│   ├── test_cpu.c
│   ├── test_memory.c
│   ├── test_disk.c
│   ├── test_process.c
│   ├── test_config.c
│   ├── test_alerts.c
│   ├── fixtures/                 # Synthetic, non-sensitive test data
│   └── test_results.md           # Real test outcomes and commands
├── docs/
│   ├── Project_Report.pdf         # Required final report
│   ├── Project_Report.md          # Editable report source (recommended)
│   ├── architecture.md           # Editable diagram source
│   ├── architecture.png          # Rendered architecture, if available
│   ├── flowchart.md              # Editable diagram source
│   ├── flowchart.png             # Rendered flowchart, if available
│   ├── demo_script.md
│   ├── viva_notes.md
│   └── screenshots/             # Actual, sanitized screenshots only
├── logs/
│   └── .gitkeep
└── build/                        # Generated; ignored by Git
```

The executable will be `./resource_monitor` at the repository root. Build objects and test executables may live in `build/`. Runtime logs default to `logs/alerts.log` and are ignored by Git. A synthetic example log may be included in documentation if clearly labeled; do not commit personal process logs.

### 4.2 Proposed module contracts

Choose concrete C types and function signatures during Phase 2. The following are design targets, not claims about existing code:

| Module | Inputs | Outputs and responsibilities |
|---|---|---|
| `utils` | File path, limits, buffer | Safe bounded reads, numeric parsing, error information, complete writes |
| `cpu` | Two CPU counter snapshots | Valid aggregate CPU utilization or unavailable/warming-up status |
| `memory` | Parsed `/proc/meminfo` | Total, available, used RAM, swap total/free/used, valid flags |
| `disk` | Filesystem path (default `/`) | Total, free, available, used, percentage, valid flag |
| `system_info` | OS queries | Uptime, optionally hostname/load averages if useful; distinguish system process count from visible scan count |
| `process` | Current/previous process snapshots and timing | Per-PID metrics and sorted top lists; handles process churn |
| `config` | Defaults, optional config file, optional CLI overrides | Validated configuration, meaningful errors |
| `alerts` | Valid metrics, sample time, thresholds, process summaries | Persistent state, transition events, log entries, recovery |
| `dashboard` | Read-only resource and process snapshots, alert state | Terminal or plain-text output; no duplicate metric collection |
| `main` | CLI options and config | Initialization, sampling, error handling, shutdown, coordination |

Use a consistent model for validity: a metric that cannot be collected is **N/A**, not a fabricated zero or stale number disguised as current. Decide how to expose error/valid flags in structs. CPU readings without a previous snapshot must show `warming up` or `N/A` instead of an invented rate.

### 4.3 User-space / kernel-space diagram (planned)

Include an updated version of this diagram in the final report after confirming the actual code paths. Library function names and observed syscall names are intentionally distinguished.

```mermaid
flowchart TD
    U[User / Terminal]
    subgraph US[User space]
        M[main: sampling and control loop]
        C[CPU module]
        R[RAM and swap module]
        P[Process module]
        D[Disk and system info modules]
        A[Alert engine and logger]
        T[Terminal dashboard]
        L[libc / Linux syscall interfaces]
        M --> C & R & P & D
        M --> A & T
        C & R & P & D & A --> L
        A --> T
    end
    subgraph KS[Kernel space]
        K[Linux kernel syscall handlers]
        F[Virtual filesystem and procfs]
        S[Scheduler and process accounting]
        MM[Memory management]
        FS[Filesystem and storage statistics]
        K --> F & FS
        F --> S & MM
        K --> MM
    end
    U --> M
    L <-->|System call boundary: requests and results| K
    T --> U
```

For the report, explain the concrete data path, e.g. `main()` → CPU module → `open()` / `read()` / `close()` → kernel procfs → CPU accounting information → calculation in user space → dashboard. Disk uses `statvfs()` (backed by a filesystem-statistics syscall on Linux); process enumeration uses directory functions; the logger writes via file-descriptor interfaces. This is a conceptual diagram, not a precise Linux kernel call graph.

### 4.4 Program execution flowchart (planned)

```mermaid
flowchart TD
    S([Start]) --> I[Parse arguments, load config, set up SIGINT/SIGTERM]
    I --> B[Collect initial snapshots]
    B --> W[Wait for next sampling interval]
    W --> Q{Exit requested?}
    Q -- Yes --> X[Close resources, free memory, restore terminal]
    X --> E([Exit])
    Q -- No --> R[Read CPU, memory, swap, disk, uptime and processes]
    R --> V[Validate data and calculate utilization from snapshots]
    V --> P[Sort visible processes by resource usage]
    P --> A[Update alert counters and states]
    A --> T{New alert or recovery transition?}
    T -- Yes --> L[Write timestamped event]
    T -- No --> D[Render dashboard]
    L --> D
    D --> N[Save current snapshots as previous]
    N --> W
```

The implementation may display a warm-up snapshot immediately before the first sleep. The final diagram must reflect the actual implementation, including one-shot mode and error handling if added.

---

## 5. Monitoring Algorithms and Data Sources

### 5.1 CPU utilization

Read the aggregate `cpu` line from `/proc/stat`, not the per-core `cpu0`, `cpu1` lines for the baseline aggregate metric. Linux exposes accumulated CPU accounting counters in clock ticks. Typical fields include `user`, `nice`, `system`, `idle`, `iowait`, `irq`, `softirq`, `steal`, `guest`, and `guest_nice`.

Use the following convention consistently:

```text
idle_all = idle + iowait
total = user + nice + system + idle + iowait + irq + softirq + steal
```

Do not add `guest` and `guest_nice` again; they are already included in other counters. Document that I/O wait is treated as idle-like for this calculation, and that the treatment of steal time and I/O wait may differ between tools. Linux's I/O-wait counter can be imperfect and may decrease; handle anomalous deltas safely rather than producing a nonsense percentage.

Take two valid snapshots separated by a measurable interval (default target one second):

```text
delta_total = total_now - total_previous
delta_idle  = idle_all_now - idle_all_previous
CPU usage (%) = 100 * (delta_total - delta_idle) / delta_total
```

If the previous snapshot is missing, total delta is zero, a counter unexpectedly decreases, or idle delta exceeds total delta, return unavailable/reset the baseline as appropriate. Never permit integer underflow or a divide-by-zero. A valid aggregate result must be within 0–100%. CPU percentage should not be calculated from a single cumulative snapshot.

Example (synthetic test data): previous total = 1000, previous idle = 600; current total = 1100, current idle = 620. Total delta = 100, idle delta = 20, CPU usage = 80%.

**OS concepts:** CPU scheduling, user/kernel execution, idle time, CPU accounting, aggregate multicore usage.

**Reference checks:** `cat /proc/stat`, `top -b -d 1 -n 2`. Compare comparable intervals and recognize differences in accounting conventions, not exact equality at arbitrary instants.

### 5.2 RAM and swap

Read `/proc/meminfo`, identifying field names rather than assuming a fixed line order. Required fields are `MemTotal`, `MemAvailable`, `SwapTotal`, and `SwapFree`.

```text
used_RAM = MemTotal - MemAvailable
RAM usage (%) = 100 * used_RAM / MemTotal
used_swap = SwapTotal - SwapFree
swap usage (%) = 100 * used_swap / SwapTotal
```

`MemAvailable` estimates memory available for new applications without swapping; it is not identical to `MemFree`. Linux uses memory for cache and buffers that may be reclaimable. Do not report all cache as unavailable application memory. If `MemAvailable` is missing, report unavailable or implement a clearly documented fallback estimate with tests; do not silently substitute `MemFree`. Validate all values and denominators. If swap is disabled (`SwapTotal == 0`), show `Disabled / N/A`, and skip swap threshold checks.

Present human-readable units (e.g., MiB/GiB) and retain precise byte or KiB values internally. Be consistent in calculations and comparisons.

**OS concepts:** physical memory, virtual address spaces, memory management, caching, paging and swap. Swap space is not identical to all virtual memory.

**Reference checks:** `cat /proc/meminfo`, `free -m`, `free -h`.

### 5.3 Disk / filesystem utilization

Use `<sys/statvfs.h>` and `statvfs("/", &info)` to query the root filesystem. The initial scope is filesystem capacity, not the physical disk's read/write speed or I/O utilization.

```text
block_size = f_frsize (use f_bsize as a documented fallback if needed)
total_bytes = f_blocks * block_size
free_bytes = f_bfree * block_size
available_bytes = f_bavail * block_size
used_bytes = (f_blocks - f_bfree) * block_size
```

Validate block counts and guard multiplication overflow where relevant. For the dashboard, use a clearly labeled `df`-style usage percentage for ordinary-user capacity:

```text
disk usage (%) = 100 * used_bytes / (used_bytes + available_bytes)
```

Also show total and available capacity where useful. The difference between free and available space may represent filesystem-reserved blocks; the displayed percentage may therefore differ from `used / total`. `df` also rounds percentages, so compare with the same definition and allow rounding differences. If the denominator is zero or `statvfs()` fails, show N/A and do not evaluate alerts for that metric.

**OS concepts:** filesystems, blocks, storage allocation, reserved capacity, system-call wrappers.

**Reference checks:** `df -h /`, `df -B1 /`.

### 5.4 Uptime and system information

Use `sysinfo()` to obtain system uptime, with appropriate error checking; `/proc/uptime` may serve as a reference or documented fallback if needed. Format seconds as days/hours/minutes/seconds. The number of processes displayed by the dashboard should be explicitly defined (e.g., number of successfully observed visible PID directories or usable process records). Do not equate this with all kernel tasks or threads; `sysinfo().procs` has different semantics and may not match the scan.

Optional: add load average and hostname if they can be implemented simply and accurately. Load average is not the same as CPU percentage; if added, explain its meaning in documentation.

**Reference checks:** `uptime`, `cat /proc/uptime`.

### 5.5 Process enumeration and process states

Use `opendir("/proc")`, `readdir()`, and `closedir()` to iterate directories. Accept only names consisting entirely of decimal PID digits with a valid positive PID. Do not rely on a directory entry's type field being available on every filesystem. Read `/proc/<pid>/stat` and, as needed, `/proc/<pid>/status`.

Capture at minimum:

| Metric | Source / interpretation |
|---|---|
| PID | Numeric directory / parsed `stat` PID |
| Process name | `comm` from `stat` or `Name` from status |
| State | `stat` state field or status state |
| User CPU time | `stat` field 14 (`utime`) |
| Kernel CPU time | `stat` field 15 (`stime`) |
| Process start time | `stat` field 22 (`starttime`), to distinguish PID reuse |
| Resident memory | `VmRSS` in status (KiB), or documented RSS pages from `stat` converted with `sysconf(_SC_PAGESIZE)` |
| CPU percentage | Change in process CPU time between samples |
| RAM percentage | RSS divided by total system RAM |

The `comm` field in `/proc/<pid>/stat` is surrounded by parentheses and may contain spaces or parentheses. Parse the PID and name boundary carefully (typically locate the final closing parenthesis before the state and remaining fields), then tokenize the remainder using documented field numbers. Do not assume naive whitespace splitting preserves field positions. Test names containing spaces and parentheses.

Linux process states to explain in the dashboard/report:

| Code | Meaning |
|---|---|
| `R` | Running or runnable |
| `S` | Interruptible sleep |
| `D` | Uninterruptible sleep |
| `T` / `t` | Stopped / tracing stop |
| `Z` | Zombie; exited, but parent has not yet collected its status |
| Other | Preserve the code or show unknown, rather than crash |

A process may exit, start, or be replaced while the scan is happening. Treat `ENOENT`, `ESRCH`, permission failures, incomplete records, or unavailable RSS as expected cases. Skip unusable records safely or mark individual unavailable fields. Match snapshots by `(PID, starttime)`, not by PID alone. Never calculate CPU rate across PID reuse. If using separate `stat` and `status` reads, recognize the possibility of process churn; avoid combining data known to belong to different process lifetimes. Sanitize control characters in process names before writing them to the terminal/logs.

### 5.6 Per-process CPU and RAM calculations

Choose and document a consistent CPU percentage convention. The recommended default is the **one-logical-CPU convention** common in Linux process monitors:

```text
process_ticks = utime + stime
delta_process_ticks = process_ticks_now - process_ticks_previous
clock_ticks_per_second = sysconf(_SC_CLK_TCK)
elapsed_seconds = measured monotonic interval between matching snapshots
process_CPU (%) = 100 * delta_process_ticks /
                  (clock_ticks_per_second * elapsed_seconds)
```

A multithreaded process can exceed 100% in this convention (e.g., approximately 200% when using two full logical CPUs). Aggregate system CPU stays within 0–100%; label the distinction in the README/dashboard or help. Record monotonic timestamps with `clock_gettime(CLOCK_MONOTONIC, ...)`, ideally near each process snapshot or with a consistently defined scan timestamp. Do not assume the interval is exactly one second if scanning takes time.

Alternative if explicitly chosen: normalize per-process CPU to the entire machine by using aggregate CPU tick deltas; document that convention and update all tests and comparisons. Do not mix both scales without labeling them.

```text
process_RAM (%) = 100 * process_RSS_bytes / total_RAM_bytes
```

RSS is an estimate of resident memory for a process and can include shared memory. Do not sum RSS values and present the total as exact physical RAM consumption; shared pages may be counted multiple times. New or invalid process samples have CPU N/A until a matching valid previous sample exists. Handle disappearing processes without leaving stale rows.

Sort processes by CPU or RAM using `qsort()` or another simple tested algorithm. Prefer separate top-five lists for CPU and RAM, or a configurable sort mode plus independently calculated top CPU/RAM contributors for alerts. Put unavailable values after valid ones. Use a stable tie-breaking rule (e.g., PID ascending). Avoid unsafe subtraction in integer comparators. Use dynamically allocated process records with checked allocation and reasonable bounds; release previous snapshots each cycle.

**OS concepts:** process identifiers, process states, scheduler accounting, process lifecycle, memory ownership versus residency, process control block information exposed by Linux. Do not claim procfs exposes a raw PCB memory structure.

**Reference checks:** `ps aux`, `ps -eo pid,comm,stat,rss --sort=-rss | head`, `top`. Note `ps` CPU percentage may represent lifetime-average usage whereas this monitor measures a recent interval. Use `top` over a similar interval for CPU comparison.

---

## 6. System Calls and OS Concepts

### 6.1 Interfaces to demonstrate

| Interface in C | Purpose | Classification / notes |
|---|---|---|
| `open()` | Access `/proc` files or open log file | libc system-call interface; Linux trace may show `openat` |
| `read()` | Transfer kernel-provided file contents to user buffer | System-call interface |
| `close()` | Release file descriptor | System-call interface |
| `write()` | Append event bytes to a log or emit output | System-call interface |
| `sysinfo()` | Retrieve uptime and system information | Linux system-call interface |
| `opendir()` | Open directory stream for process enumeration | Library function; uses underlying kernel interfaces |
| `readdir()` | Iterate process directory entries | Library function; trace may show `getdents64` |
| `closedir()` | Release directory stream | Library function; backed by file descriptor cleanup |
| `statvfs()` | Filesystem statistics | Library interface; Linux trace may show `statfs` |
| `clock_gettime()` | Measure monotonic elapsed time | POSIX interface; may use vDSO without a visible syscall |
| `nanosleep()` | Suspend monitor between samples | POSIX system-call interface; trace may show `clock_nanosleep` |
| `sigaction()` | Install signal handlers | POSIX interface; trace may show `rt_sigaction` |
| `sysconf()` | Clock ticks/page size | Library interface; not necessarily a syscall |
| `kill()` | Send signal to a selected process | Optional only; not needed for baseline |

Do not describe every library function as a direct system call. Actual syscall names depend on the libc, architecture, kernel, and runtime implementation. The report and viva should identify both source-level interfaces and observed trace names accurately. A syscall boundary transition is not necessarily a scheduler context switch.

### 6.2 Illustrative low-level example (for learning; not full production code)

```c
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    char buffer[4096];
    int fd = open("/proc/meminfo", O_RDONLY);
    if (fd == -1) {
        perror("open");
        return 1;
    }
    ssize_t n = read(fd, buffer, sizeof(buffer) - 1);
    if (n == -1) {
        perror("read");
        close(fd);
        return 1;
    }
    buffer[n] = '\0';
    printf("%s", buffer);
    close(fd);
    return 0;
}
```

This explains file descriptors and user/kernel communication. Production code must read until EOF or a safe size limit and handle interrupted/partial operations instead of relying on a single `read()`.

### 6.3 Course concept mapping

| OS concept | Concrete project demonstration |
|---|---|
| User mode and kernel mode | User-space program queries kernel-managed resource data |
| System calls | File descriptors, read/write, process enumeration, filesystem statistics, signal setup |
| Process management | PID, state, process creation/exit handling, PID reuse |
| CPU scheduling | Observes allocated CPU time; calculates interval-based utilization |
| Memory management | Total/available/used RAM, per-process resident memory |
| Virtual memory | Discusses virtual address space, physical residency and swap separately |
| Filesystem management | procfs virtual information, root filesystem capacity, blocks and reserved space |
| Resource allocation | Observes how limited resources are consumed, does not allocate them itself |
| I/O | Reads procfs, writes log files, renders to terminal |
| Signals | Handles Ctrl+C and optionally SIGTERM for orderly shutdown |
| Timing | Periodic sampling without continuous busy waiting |
| Concurrency | Kernel processes may change while scanned; optional threads only after baseline |

---

## 7. Unique Feature: Persistent Resource Alerts and Process Identification

### 7.1 Purpose

A typical resource display tells the user what is happening right now. Our distinctive academic feature combines configurable thresholds, persistence detection, useful process context, and timestamped event history. Brief spikes should not flood the user with warnings; sustained abnormal usage should trigger one meaningful event, followed by a recovery when usage normalizes.

This feature is distinctive within our project's scope, not a claim that no existing monitoring software has alerts.

### 7.2 Proposed defaults

| Resource | Warning | Critical | Context when alert triggers |
|---|---:|---:|---|
| Aggregate CPU | 80% | 95% | Highest valid recent-CPU process (PID/name/CPU%) |
| RAM | 80% | 95% | Highest valid RSS process (PID/name/RAM%) |
| Root filesystem | 85% | 95% | Filesystem path, used/available capacity; no unsupported PID attribution |
| Swap | 50% | 90% | Swap used/total; no unsupported PID attribution |

Default sampling interval: approximately 1 second. Default persistence: 5 consecutive valid samples. These values are design defaults, not official OS standards. With one-second sampling, five high samples represent approximately five sampling intervals; do not promise exactly five seconds of elapsed time since the first high reading. The UI should state `5 consecutive samples` or display separately measured duration. If the student prefers a strict elapsed-time threshold instead, implement it explicitly using monotonic time and update the tests/documentation.

### 7.3 Configuration contract

Proposed `config/thresholds.conf` (simple `key=value` format; comments supported):

```ini
# Percentage thresholds (0 < warning < critical <= 100)
cpu_warning=80
cpu_critical=95
ram_warning=80
ram_critical=95
disk_warning=85
disk_critical=95
swap_warning=50
swap_critical=90

# Sampling and alert behavior
interval_seconds=1
persistence_samples=5
top_count=5
filesystem_path=/
log_path=logs/alerts.log
```

Configuration rules:

- Use compiled defaults; default config file may override them if present. A user-explicit `--config` file must exist and parse successfully, or the program must fail clearly.
- CLI overrides config file values when implemented. Document precedence and defaults in `--help` and README.
- Parse numeric values robustly (reject non-numeric text, trailing junk, non-finite values, overflow and values out of range). Permit intentionally low positive warning thresholds for safe demo testing.
- Validate `warning < critical`, positive bounded refresh interval, positive bounded persistence count and a reasonable top count (e.g. 1–50). Use documented chosen ranges; tests must reflect them.
- Reject or report unknown keys and duplicate keys clearly; choose and document consistent behavior. Do not silently ignore configuration typos.
- No root requirement. Log path defaults to repository-local logs; the app should handle missing/unwritable log directories with a visible error (or create the default directory safely).
- Do not change production defaults just to make a demo work. Use a temporary ignored config or CLI override and restore normal behavior afterward.

### 7.4 State-machine specification

Maintain independent alert state per resource: `NORMAL`, `WARNING`, `CRITICAL`, with separate consecutive warning and critical sample counters. This implementation policy is a proposed refinement to make the earlier roadmap unambiguous and testable.

1. A valid sample at or above the warning threshold increments the warning counter; otherwise reset it. A valid sample at or above critical increments the critical counter; otherwise reset it. Cap counters at the configured persistence to prevent overflow.
2. In `NORMAL`, a confirmed critical condition (critical counter >= persistence) takes precedence over a confirmed warning. Otherwise transition to `WARNING` when warning counter reaches persistence. No log event for a temporary spike.
3. In `WARNING`, transition to `CRITICAL` only after the critical condition has persisted for the configured number of samples. If a valid sample drops below the warning threshold, transition to `NORMAL` and log recovery.
4. In `CRITICAL`, if a valid sample drops below warning, transition directly to `NORMAL` and log recovery. If it remains at/above warning but below critical, transition to `WARNING` and log a downgrade. This simple immediate recovery/downgrade policy is acceptable for baseline; optional hysteresis can reduce flapping later if implemented and documented.
5. Never log the same severity every refresh. Log only transitions (entry, escalation, downgrade, recovery). A new sustained event after recovery should log again.
6. If a metric is unavailable, reset pending counters so unavailable samples cannot satisfy persistence. Do not generate a new alert or false recovery from missing data; mark any existing alert as unverified until a new valid sample arrives. If swap is disabled, show it as not applicable.
7. Each event includes time, resource, transition, utilization, threshold and relevant context. The dashboard displays active alerts even if the log write fails; show a clear logging error rather than crashing or falsely claiming success.

Pseudocode (adapt to actual C implementation):

```text
for each resource:
    if not sample.valid:
        reset pending counters
        mark reading unavailable
        keep previous active severity as unverified
        continue

    update consecutive warning and critical counters
    previous = current_severity

    if usage < warning_threshold:
        current_severity = NORMAL
    else if critical_count >= persistence_samples:
        current_severity = CRITICAL
    else if previous == CRITICAL:
        current_severity = CRITICAL if usage >= critical_threshold else WARNING
    else if previous == WARNING or warning_count >= persistence_samples:
        current_severity = WARNING
    else:
        current_severity = NORMAL

    if previous != current_severity:
        create event, attach suitable context
        attempt log append
```

Test boundary equality (`>=`), isolated spikes, five consecutive highs, interruptions in persistence, direct critical entry, warning-to-critical escalation, critical-to-warning downgrade, recovery, repeat suppression, new alerts after recovery, and invalid data. Unit tests must not rely on the actual computer being under load.

### 7.5 Logging

Use a timestamped, human-readable append-only text log with a consistent format. Example (illustrative only, not evidence):

```text
2026-11-25T12:00:05+0500 | CPU | NORMAL->WARNING | usage=87.0% | warning=80.0% | critical=95.0% | samples=5 | top_pid=2451 | top_name=stress-ng | top_cpu=72.4%
2026-11-25T12:00:20+0500 | CPU | WARNING->NORMAL | usage=12.0% | warning=80.0% | critical=95.0%
```

Use `open(log_path, O_WRONLY | O_CREAT | O_APPEND, 0644)` (or a stricter mode), format a bounded event record, handle partial `write()` operations and `EINTR`, and `close()` safely. If the team chooses to maintain an open log descriptor for performance, close it during shutdown and explain the design. Use wall-clock time for the event timestamp and monotonic time for elapsed sampling calculations. Sanitize process names and avoid storing full command lines or environment variables. Log failures should be visible without terminating the entire monitor.

---

## 8. Dashboard and Command-Line Interface

### 8.1 Target appearance (illustrative mockup)

```text
============================================================
 SYSTEM RESOURCE MONITOR | CS311 Operating Systems
 Ubuntu Linux | Refresh: 1s | Uptime: 2h 34m | Visible PIDs: 142
============================================================
 CPU    [#################---]  87.0%
 RAM    [############--------]  62.0%  4.96 / 8.00 GiB
 Disk / [########------------]  41.0%  Available: 59.0 GiB
 Swap   [##------------------]  12.0%

 TOP 5 PROCESSES BY CPU (100% = one logical CPU)
 PID       NAME                  STATE     CPU%      RAM%
 2451      stress-ng             R        72.4       2.1
 1820      firefox               S         9.2      18.5
 1034      gnome-shell           S         3.8       6.4
 3012      code                  S         1.2      12.6
 3150      resource_monitor      R         0.4       0.1

 ACTIVE ALERTS
 WARNING: CPU above 80% for 5 consecutive samples.
 Possible contributor: stress-ng (PID 2451).
 Event log: logs/alerts.log

 Ctrl+C to exit
============================================================
```

All values above are fictional design examples. Do not put them in production code or present them as measured results.

### 8.2 UI behavior

- Update automatically at a configurable interval, default one second.
- Use ANSI escape codes only when stdout is a suitable terminal and color/interactive output is enabled. Provide plain-text/no-color output for redirection and automated tests.
- Display actual values, units, valid/warm-up states, process sort mode, PID count definition, current alerts and visible logging errors. Disabled swap should show `Disabled` rather than a misleading 0% alert state.
- Keep text readable on a normal terminal; truncate/sanitize long process names, avoid wrapping when possible. Color may reinforce warning states but must not be the only means of conveying them.
- Use a sleep-based polling loop rather than busy waiting. Consider absolute monotonic deadlines or explicitly document that the sampling interval includes processing overhead; measured elapsed time is used for CPU rates.
- Handle Ctrl+C (`SIGINT`) and optionally `SIGTERM` using `sigaction()` and a `volatile sig_atomic_t` stop flag. The signal handler should set the flag only; perform allocation cleanup, logging, terminal restoration and printing in normal control flow. Handle interrupted sleep promptly.
- Do not require interactive process termination, raw keyboard mode, or an ncurses dependency for baseline. If interactive sorting is not implemented, CLI sorting is sufficient.

### 8.3 Proposed CLI contract

Implement the following practical options by Phase 5 where feasible. Keep the final README and tests aligned with the actual options implemented. `--samples` and `--plain` are especially useful for automated tests and tracing.

```bash
./resource_monitor --help
./resource_monitor
./resource_monitor --config config/thresholds.conf
./resource_monitor --interval 2
./resource_monitor --sort cpu
./resource_monitor --sort memory
./resource_monitor --samples 3 --plain
./resource_monitor --no-color
```

`--samples N` means collect/print N monitoring updates after the initial baseline, so interval-based CPU data can be valid. `--plain` disables screen-clearing and terminal control sequences. `--no-color` disables color. Unknown options and invalid inputs should return a meaningful message and nonzero exit status. No `sudo` should be required to run the monitor. Prefer `getopt_long()` or a small well-tested parser.

---

## 9. Build, Git and Documentation Standards

### 9.1 Makefile contract

Create a Makefile with meaningful targets as the relevant code becomes available:

```bash
make                       # Build ./resource_monitor
make test                  # Build and execute deterministic unit tests
make clean                 # Remove generated executable and build artifacts
# Recommended additional targets, if implemented:
make debug                 # Debug build
make sanitize              # Sanitizer build/test (ASan/UBSan where supported)
```

Use separate compilation, header dependencies (e.g., `-MMD -MP`), reusable compiler flags, `.PHONY` targets, and a safe `clean` target limited to generated build files. Do not accidentally delete source, documentation or user logs. Test targets must return nonzero on failed assertions. Do not install dependencies or run stress workloads from Makefile targets.

### 9.2 `.gitignore` baseline

```gitignore
/build/
/resource_monitor
*.o
*.d
*.log
/logs/*
!/logs/.gitkeep
/config/demo.local.conf
/config/*.local.conf
.env
.env.*
!.env.example
*.swp
*~
.vscode/
```

Adapt for actual generated files. Do not ignore the required project report or the tracked default configuration. Do not include the original instructor PDF in a public repository without permission; reference it in private planning or document the requirements in the report.

### 9.3 Git workflow

If starting fresh and authorized, initialize Git from the actual project directory (avoid nested Git repositories):

```bash
git init -b main
git status --short --branch
# After reviewing appropriate files:
git add README.md ROADMAP.md PROJECT_PROGRESS.md Makefile .gitignore src include config tests docs logs
git diff --cached --stat
git commit -m "chore: initialize resource monitor project"
```

Adjust `git add` paths to files actually present. Check Git identity if needed; never fabricate author names or change global identity without permission. Each teammate should make authentic commits for their own contributions. If branches are useful, use descriptive feature branches and review changes before merging. Do not make branch workflow unnecessarily complicated for a small team.

Suggested milestone commits (use only after matching work is complete):

| Phase | Proposed commit message |
|---|---|
| 1 | `chore: initialize resource monitor project` |
| 2 | `feat: collect CPU memory swap disk and uptime metrics` |
| 3 | `feat: enumerate processes and calculate resource usage` |
| 4 | `feat: add configurable persistent alerts and event logging` |
| 5 | `feat: integrate live dashboard and graceful shutdown` |
| 6a | `test: validate monitor behavior and system call evidence` |
| 6b | `docs: complete report README demo and viva notes` |
| 7 | `feat: add <approved optional feature>` |

Publishing (only once the student authorizes the actual remote and visibility):

```bash
git remote -v
# Use the actual student-created repository URL, not the placeholder:
git remote add origin https://github.com/YOUR_USERNAME/OS_System_Resource_Monitor.git
git push -u origin main
```

If `origin` already exists, inspect it instead of blindly adding/replacing it. The student may use GitHub CLI or a browser to create the repository. Do not request plaintext credentials. Verify the submitted URL is accessible to the instructor, including private repository permissions if applicable.

### 9.4 Progress tracker template

Create `PROJECT_PROGRESS.md` at Phase 1 and keep it updated. Example initial content:

```markdown
# Project Progress

## Phase overview
| Phase | Status | Evidence / commit |
|---|---|---|
| 1. Setup | NOT STARTED | — |
| 2. Core resource metrics | NOT STARTED | — |
| 3. Process monitoring | NOT STARTED | — |
| 4. Persistent alerts | NOT STARTED | — |
| 5. Dashboard and integration | NOT STARTED | — |
| 6. Testing, report, demo and submission | NOT STARTED | — |
| 7. Optional enhancements | NOT STARTED / OPTIONAL | — |

## Current task
- Next action:
- Current environment:
- Blockers:

## Decisions and deviations from roadmap
- [Date] Decision, reason, and impact.

## Phase checkpoints
- Add a dated checkpoint after each phase with files, commands, actual tests, limitations, and commit status.

## Student/instructor confirmations
- [ ] Team size and members confirmed.
- [ ] Project registered and instructor accepts scope.
- [ ] Current semester dates confirmed.
- [ ] Repository access and submission verified.
```

Use statuses `NOT STARTED`, `IN PROGRESS`, `COMPLETE`, `PARTIALLY COMPLETE`, `BLOCKED`, or `OPTIONAL/SKIPPED`. Keep documentation factual and avoid arbitrary completion percentages.

## 10. Proposed Schedule and Team Organization

The original roadmap assumed roughly four weeks from 24 November to 22–23 December, subject to confirming the current semester dates. Use the schedule as a planning aid, not a hard promise. If starting later or working faster, retain the phase sequence and acceptance gates rather than delaying unnecessarily.

| Phase | Suggested effort | Main deliverable |
|---|---|---|
| 1. Environment and repository | 1–2 days | Reproducible starter build and tracking |
| 2. Core metrics | 4–6 days | Verified CPU, RAM, swap, disk, uptime readings |
| 3. Process monitoring | 3–5 days | Correct process snapshots and top consumers |
| 4. Unique alert mechanism | 3–4 days | Tested configurable alerts and logs |
| 5. Dashboard and integration | 2–3 days | Complete usable terminal application |
| 6. Testing and submission | 3–5 days | Tested repo, report, diagrams, demo and viva notes |
| 7. Optional enhancements | Only if baseline complete | Small approved improvement, if useful |

Tasks can overlap across team members, but integration follows dependency order. Aim to finish the core app well before the confirmed demo date and keep a buffer for debugging and viva preparation. Register the project by the instructor-confirmed selection deadline, independently of implementation progress.

### Suggested responsibilities for a three-member team

| Member | Primary responsibility |
|---|---|
| Member 1 | CPU, memory/swap, disk, uptime, low-level I/O, tests for those modules |
| Member 2 | Process enumeration/rate calculations, sorting, configuration, alerts and logging |
| Member 3 | Main loop, dashboard, integration, testing coordination, diagrams and GitHub organization |

All members contribute to documentation, testing and the demo. Every member must understand the whole project, not only their assigned module. Actual names, IDs, and contributions must be supplied by the student, not invented. If there are fewer than three members, combine responsibilities.

---

## 11. Detailed Implementation Phases (Execution Checklist)

Codex: execute these phases in order. Each contains actionable work, tests, required deliverables, and an exit gate. Update the progress tracker as work proceeds.

### PHASE 1 — Environment, Repository and Project Foundation

**Objective:** Establish an organized, reproducible, version-controlled project without implementing the entire application at once.

**Tasks:**

- [ ] Inspect existing repository, files, branch, Git status, compiler, OS, shell, and Linux environment access.
- [ ] Identify whether the student is developing directly in Ubuntu, through Hyper-V/SSH, or from another environment. Record actual commands and relevant limitations.
- [ ] Confirm course handout requirements; flag Fall 2025 date mismatch and custom syscall scope for student confirmation. Prepare registration description from Section 2.3. Do not mark student actions complete without confirmation.
- [ ] Create the project folder `OS_System_Resource_Monitor` if starting from scratch, or adapt the existing project folder without nesting repositories.
- [ ] Add `README.md`, a copy of this file as `ROADMAP.md`, `PROJECT_PROGRESS.md`, `.gitignore`, initial `Makefile`, and minimal `src/main.c`. Create necessary directories and `logs/.gitkeep`. Only create files needed at the current stage.
- [ ] Write a small compilable C entry point that prints the project name and indicates the starter status, then exits normally.
- [ ] Build with strict useful compiler warnings; establish output path `./resource_monitor` and generated directory `build/`.
- [ ] Add initial README sections: project objective, planned features, dependencies, current status, compilation/execution commands and phase workflow. Label unimplemented features as planned.
- [ ] Initialize Git if appropriate and authorized; inspect ignored files and review changes. Prepare the first commit.

**Verification:**

```bash
make
./resource_monitor
make clean
make
# If Git has been initialized:
git status --short --branch
git diff --stat
git check-ignore resource_monitor build/example.o logs/alerts.log
```

If `make test` is not implemented yet, explicitly say so. Do not create a meaningless always-successful test just to satisfy a command.

**Deliverables:** Working starter, initial README/Makefile/ignore rules, progress tracker, environment notes, initial Git checkpoint or proposed commit.

**Exit gate:** A clean build succeeds in the intended Linux environment (or the Linux test is explicitly pending if blocked), starter runs, clean target removes only generated files, repository structure is understandable, and student knows where and how to run the project. Student confirms scope/deadlines separately.

**Suggested commit:** `chore: initialize resource monitor project`

**Student learning:** Compilation vs execution, source/header files, Makefile, Git, user-space program, project directory vs VM environment.

### PHASE 2 — Core System Resource Monitoring

**Objective:** Obtain real CPU, RAM, swap, disk and uptime data without process monitoring or a complex UI.

Implement small modules incrementally in this order:

**2A — Common file I/O and CPU:**

- [ ] Implement a bounded read helper using `open`, `read`, `close`, with clear error handling and NUL termination. Support partial reads and `EINTR`; enforce a maximum size and detect truncation where relevant.
- [ ] Define CPU snapshot and result structs in `include/cpu.h` and implement parsing in `src/cpu.c` per Section 5.1.
- [ ] Take two snapshots separated by an interval and compute the aggregate CPU percentage from deltas.
- [ ] Handle first sample, zero delta, anomalous counters, missing data and guest accounting correctly.
- [ ] Add deterministic CPU tests including synthetic 80% example, idle-only, full busy, guest counters, malformed input and counter resets.

**2B — Memory and swap:**

- [ ] Implement parsing of `/proc/meminfo` in `src/memory.c`, independent of field order.
- [ ] Retrieve total/available/used RAM and total/free/used swap. Validate units and handle missing fields, impossible values, zero RAM total and disabled swap.
- [ ] Add unit fixtures for normal RAM/swap, missing `MemAvailable`, no swap, invalid fields and out-of-order lines.

**2C — Disk and uptime:**

- [ ] Implement `src/disk.c` with `statvfs()`; monitor root filesystem and document the usage formula and reserved-block distinction.
- [ ] Implement `src/system_info.c` with `sysinfo()` uptime. Add human-readable time formatting.
- [ ] Test filesystem arithmetic with a synthetic struct and live valid/invalid paths; test uptime formatting and failed query handling as feasible.

**2D — Integrate and verify:**

- [ ] Extend `main.c` to produce a readable plain-text sample of all real core metrics, including a valid CPU interval reading.
- [ ] Update Makefile with actual module compilation and deterministic tests.
- [ ] Compare measurements with standard Linux utilities using comparable timing and units. Capture actual results and explain any differences.
- [ ] Update README, test results and tracker. Avoid building the final dashboard prematurely.

**Verification commands:**

```bash
make clean && make
make test
./resource_monitor
cat /proc/stat
top -b -d 1 -n 2
free -m
cat /proc/meminfo
df -h /
df -B1 /
uptime
cat /proc/uptime
```

At this stage, `./resource_monitor` may be a one-shot core metrics demonstration; document the actual behavior. If it already loops, stop with Ctrl+C.

**Deliverables:** Working CPU, memory/swap, disk, and uptime modules, headers, deterministic tests, plain output, measured reference comparisons.

**Exit gate:** Compiles without unresolved warnings, tests pass, valid values and unavailable states are handled correctly, no root needed, CPU is based on two snapshots, disk semantics documented, swap-disabled systems work, no obvious file descriptor leaks, and comparisons with Linux tools are recorded or explicitly pending.

**Suggested commit:** `feat: collect CPU memory swap disk and uptime metrics`

**Student learning:** File descriptors, procfs vs ordinary files, CPU counters and delta calculations, memory availability vs free RAM, swap, filesystem blocks, user/kernel boundary, and system-call wrappers.

### PHASE 3 — Process Monitoring and Top Resource Consumers

**Objective:** Implement the most technically important process-management component, with correct per-process usage calculations.

**Tasks:**

- [ ] Define a process snapshot structure holding PID, sanitized name, state, CPU ticks, start time, timestamp, RSS and validity flags. Design memory ownership and cleanup explicitly.
- [ ] Enumerate `/proc` with directory functions, selecting positive numeric PID entries only.
- [ ] Implement and test `/proc/<pid>/stat` parsing, including names with spaces/parentheses and correct documented field indices. Retrieve RSS through the chosen documented method.
- [ ] Handle disappearing, new, inaccessible, malformed or replaced processes safely. Never treat permission failure as zero utilization. Match by PID and start time to avoid PID reuse errors.
- [ ] Take two process snapshots and calculate recent CPU usage using the selected convention in Section 5.6 and monotonic elapsed time. Calculate RAM percentage using total RAM from Phase 2.
- [ ] Implement sorting and top CPU/RAM lists. Test ordering, ties, N/A ordering, fewer than five processes and empty results. Make top contributor lookup independent of display sort mode.
- [ ] Include visible process count with a precise definition; avoid equating it with all threads/tasks.
- [ ] Integrate plain process output with the core resource sample. Retain/release snapshots safely each cycle as needed.
- [ ] Add tests for PID reuse, new process warm-up, invalid elapsed time, disappearing processes, counter regression, high multicore percentages, RSS conversion and resource sorting.
- [ ] Verify against `ps` and `top`; note lifetime vs interval CPU difference.

**Verification commands:**

```bash
make && make test
./resource_monitor
ps aux
ps -eo pid,comm,stat,rss --sort=-rss | head
top -b -d 1 -n 2
# Inspect a currently visible process; replace PID with an actual PID:
cat /proc/PID/stat
cat /proc/PID/status
```

Optional safe churn check in Ubuntu: start `sleep 3 &`, observe it if possible, then let it exit while monitoring. Do not send signals to unrelated processes. Later integration tests should repeat this check over multiple scans.

**Deliverables:** Process parser/snapshot module, top consumer selection, process unit tests, live comparison evidence, documented CPU percentage convention.

**Exit gate:** CPU/RAM process calculations use real data and documented units, correct parsing and sorting tests pass, process churn does not crash the program, PID reuse is handled, resources are freed, and process rows do not silently contain fake values.

**Suggested commit:** `feat: enumerate processes and calculate resource usage`

**Student learning:** Process identification, process states, CPU scheduling/accounting, PID reuse, clock ticks, process lifetime and RSS, shared memory, sorting and snapshot design.

### PHASE 4 — Unique Function: Configurable Persistent Alerts and Logging

**Objective:** Complete the instructor-required distinctive project function and prove that it works with deterministic tests and actual runtime data.

**Tasks:**

- [ ] Implement `config/thresholds.conf` and config parser per Section 7.3. Validate defaults, overrides, malformed values, threshold ordering, range limits, duplicate/unknown keys and missing explicit files.
- [ ] Add `include/alerts.h` and `src/alerts.c` with independent resource state and counters, following Section 7.4. Keep the transition logic testable without I/O.
- [ ] Implement `NORMAL`, `WARNING`, `CRITICAL` and recovery/downgrade events, including equality at threshold, persistence reset, invalid data and duplicate suppression.
- [ ] Attach highest valid CPU/RAM consumer details to relevant events. If no valid contributor exists, state unavailable. Include filesystem/swap details without making unsupported process attribution claims.
- [ ] Write event records to `logs/alerts.log` via low-level interfaces, handling timestamp, append, permissions, interrupted/partial writes and errors. Avoid unsafe process name output.
- [ ] Integrate the alert engine into the monitoring loop or a temporary plain-text demonstration. Ensure invalid readings are skipped correctly and active alerts remain visible with logging failure.
- [ ] Test using fixtures rather than requiring actual high system load. Then perform a safe controlled live alert and recovery test in Ubuntu, using an ignored temporary demo configuration if necessary.
- [ ] Document threshold defaults, config precedence, event format, and state-machine behavior in README and progress tracker.

**Required deterministic alert test scenarios:**

| Scenario (default persistence = 5) | Expected behavior |
|---|---|
| CPU 79.9% for any number of samples | NORMAL, no alert |
| CPU 80% for 4 consecutive samples | NORMAL, no event |
| Fifth CPU sample at 80% | WARNING transition, one event |
| CPU 87% for another 10 samples | Remain WARNING, no duplicate events |
| CPU drops to 79% | NORMAL recovery event, counters reset |
| CPU 95% for 5 samples from NORMAL | CRITICAL transition, one event (assuming no earlier warning) |
| WARNING followed by 5 samples at 95% | CRITICAL escalation |
| CRITICAL drops to 85% | WARNING downgrade |
| CRITICAL drops below 80% | NORMAL recovery |
| High samples interrupted by low or invalid sample | Pending counter resets; no premature event |
| Unavailable reading during active alert | No false recovery; current severity unverified |
| No swap configured | No swap alert |
| Two resources simultaneously sustained above threshold | Independent alerts and event records |
| Log path unwritable | Monitor remains usable, error visible |

Use temporary directories for automated log tests and never overwrite existing real logs. Validate event content and transition counts, not just whether a file exists.

**Live demo check:** Use the safe workflow in Section 12.3 to create brief controlled CPU load in the VM. Lower CPU warning threshold if a single busy worker does not exceed the aggregate default on a multicore VM. Wait for persistence, inspect the log, allow load to stop and confirm recovery. Do not artificially fabricate readings in production code to force an alert.

**Deliverables:** Config module and sample config, alert state machine, logger, deterministic alert/config tests, actual live alert evidence or explicit pending status.

**Exit gate:** All state-machine/config tests pass, event logs contain correct transitions without duplicate events, missing data and write failures are handled, and the unique function can be explained with a simple example. Real Linux validation is performed or clearly marked as outstanding.

**Suggested commit:** `feat: add configurable persistent alerts and event logging`

**Student learning:** Threshold algorithms, persistence, state machines, low-level file writes, timestamping, distinction between detection and diagnosis, why CPU and memory can be associated with top consumers but disk/swap cannot automatically be attributed.

### PHASE 5 — Live Dashboard, Main Loop and Integration

**Objective:** Deliver a complete working terminal-based application integrating all modules.

**Tasks:**

- [ ] Build the coordinated main loop: load config, setup signals, acquire initial snapshots, sample periodically, calculate rates, sort, evaluate alerts, render, maintain previous snapshots and clean up.
- [ ] Use `nanosleep()` or an appropriate monotonic timing approach; handle interrupted sleep and avoid a busy loop. Measure actual elapsed time for rates rather than assuming exact one-second timing.
- [ ] Implement terminal output with bars, resource values, units, process table, sort mode, uptime, count, alert status and log status. Use live collected data only.
- [ ] Provide clear warm-up/unavailable/disabled states. Safely sanitize/truncate process names and handle fewer than the configured number of processes.
- [ ] Support plain/non-interactive output and a finite sample-count option. Implement CLI options from Section 8.3 or record justified changes and update documentation/tests.
- [ ] Make ANSI screen clearing/color conditional on terminal capability and user options. No escape sequences in plain mode. Flush output as needed.
- [ ] Install safe signal handlers for Ctrl+C and optionally SIGTERM. Free process arrays, release resources and restore terminal state in normal control flow.
- [ ] Test repeated refresh, sorting, custom interval, invalid arguments, redirected output, finite samples, signal shutdown, and alert display/recovery.
- [ ] Review module integration and remove obsolete temporary code. Keep simple architecture; do not add unnecessary threading.
- [ ] Update README usage, actual architecture/flow diagram sources, progress tracker and test results.

**Verification commands (adjust to actual implemented CLI):**

```bash
make clean && make && make test
./resource_monitor --help
./resource_monitor --samples 3 --plain
./resource_monitor --sort memory --samples 3 --plain
./resource_monitor --interval 2 --samples 2 --plain
./resource_monitor --samples 2 --plain > /tmp/resource-monitor-demo.txt
./resource_monitor --config /path/that/does/not/exist
./resource_monitor --interval 0
./resource_monitor   # interactive; press Ctrl+C after several updates
```

Check nonzero return codes for invalid arguments (e.g. `echo $?` immediately after a command). If tests use `/tmp`, use `mktemp` or a unique temporary path rather than overwriting unrelated files. Check the interactive program exits promptly, no terminal corruption occurs, and it does not continuously consume a CPU core.

**Deliverables:** Fully integrated executable, final baseline dashboard, CLI/config support, safe cleanup, updated docs and integration evidence.

**Exit gate:** All essential metrics and unique alert behavior are integrated; multiple refreshes work; process display uses real rates; dashboard can run as a normal user; plain output and finite sample count work; Ctrl+C cleans up; no known critical crashes, calculation defects, or unexplained compilation warnings.

**Suggested commit:** `feat: integrate live dashboard and graceful shutdown`

**Student learning:** Main control flow, polling vs busy waiting, signals, user/kernel interaction, separation of logic from presentation, error handling and integration.

### PHASE 6 — Final Testing, Report, GitHub, Demo and Viva

**Objective:** Convert a working program into a defensible, reproducible academic submission covering every instructor requirement.

**6A — Testing and evidence:**

- [ ] Run clean build and deterministic unit tests. Resolve warnings and failed tests. Run a debug/sanitizer build where supported; record exact commands and any environment limitations.
- [ ] Perform live comparisons with `/proc`, `top`, `free`, `df`, `ps` and `uptime` per Section 12. Record actual values, time windows, formulas, units and differences; do not demand exact equality for changing metrics.
- [ ] Perform controlled CPU-load alert and recovery test. Test RAM/disk/swap alert logic with fixtures and safe threshold overrides where applicable; never fill disk or exhaust memory.
- [ ] Test process churn, permission limitations, malformed config, missing log destination, disabled swap if applicable, valid/unavailable metrics, finite output and Ctrl+C.
- [ ] Observe actual system calls with `strace`; capture small sanitized excerpts showing paths and relevant calls. Distinguish expected calls from those actually observed.
- [ ] Measure monitor overhead qualitatively or with a documented short observation; check memory stability and absence of busy-waiting. Do not invent performance numbers.
- [ ] Capture real dashboard and alert screenshots on the target Ubuntu system, or have the student capture them using the supplied instructions. Redact unnecessary personal information. Do not use mockups as test evidence.
- [ ] Populate `tests/test_results.md` with actual command, expected outcome, actual outcome, status and evidence. Record pending tests and limitations explicitly.

**6B — Documentation:**

- [ ] Update `README.md` with actual features, dependencies, configuration, build/run/test/trace commands, architecture summary, unique feature, limitations, and repository layout.
- [ ] Create the editable project report and generate `docs/Project_Report.pdf` following Section 13. Ask for real course/team/instructor details if needed; use clearly marked placeholders until supplied. Do not invent names, student IDs, screenshots or results.
- [ ] Include the actual system-call architecture and execution flow diagrams, with rendered versions if feasible, and explanation of C functions versus kernel syscall names.
- [ ] Prepare `docs/demo_script.md` and `docs/viva_notes.md` based on actual code, including source-file/function references for important features.
- [ ] Check the report PDF is present, readable, complete and consistent with the README/code. If PDF creation is not possible in the current environment, produce the editable source and explicit export instructions; mark the required PDF pending. Do not treat an unrendered Markdown report as the completed PDF submission.

**6C — GitHub and submission:**

- [ ] Inspect tracked files; exclude generated binaries, runtime logs, private details, tokens and unrelated work. Verify required source, Makefile, config, tests, README and report are tracked.
- [ ] Make authentic milestone commits as appropriate and check repository history.
- [ ] Test from a clean clone in a separate temporary folder, not by destroying the working tree. Use the local repository if remote publication is pending; repeat with the actual remote before submission when authorized.
- [ ] Publish/push only with explicit user authorization and the correct GitHub remote; confirm instructor access/visibility.
- [ ] Rehearse demo, including reliable alert activation, actual syscall trace and log evidence. Prepare backup screenshots in case of environment issues, but do not represent screenshots as a live run.
- [ ] Confirm actual deadline, registration, team information, final repository URL and instructor submission procedure. The student must submit the link and attend the viva.

**Deliverables:** Clean validated baseline source, test evidence, completed README, required report PDF, diagrams, screenshots, demo script, viva notes, GitHub repository link (when actually published), final tracker and known limitations.

**Exit gate:** Every instructor requirement is mapped to concrete evidence; baseline features are functional and reproducible in the intended Linux environment; report PDF includes all five mandatory sections; a fresh clone builds and runs; the repository is accessible to the instructor; pending student-only tasks are clearly identified. Never declare final submission complete until the student has actually submitted the link.

**Suggested commits:** `test: validate monitor behavior and system call evidence` and `docs: complete report README demo and viva notes`

**Student learning:** Testing scientific/technical claims, reproducibility, reading syscall traces, explaining limitations, and defending actual design decisions.

### PHASE 7 — Optional Enhancements (Only After Baseline Passes)

Do not start until Phase 6 core deliverables are complete, the schedule allows it, and the student approves a specific improvement. Use a separate branch or checkpoint, preserve a working baseline, add tests, and update documentation. Skip entirely if it risks the deadline.

| Enhancement | Difficulty | OS value / decision |
|---|---|---|
| CSV resource history | Easy | Useful reproducible records; handle output size/privacy |
| Simple historical CPU graph | Easy | Helps visualize interval measurements |
| Per-core CPU monitoring | Moderate | Demonstrates multicore CPU accounting |
| Interactive sort selection | Moderate | Improve usability if terminal handling remains simple |
| POSIX multithreading | Moderate | Demonstrates synchronization; only if a real design benefit exists; use mutexes and clear shutdown |
| Manual process termination | Moderate | Optional signals demonstration only; explicit confirmation and permission checks, never auto-kill or target unrelated processes |
| GUI | High | Not necessary; avoid unless explicitly requested |
| Custom kernel system call | High | Separate instructor-approved kernel project scope; do not modify kernel by default |
| Machine learning | High | Outside core OS objective; not necessary |

If a new feature is added, repeat relevant regression tests and update the report/demo. Do not describe unimplemented optional features as completed.

---

## 12. Comprehensive Testing and Demonstration Evidence

### 12.1 Test strategy and test evidence table

Use three levels of verification: deterministic unit tests for parsers/formulas/state machines, Linux integration tests for live data and process lifecycle, and manual acceptance tests for UI/demo/repository reproduction.

In `tests/test_results.md`, use this template (example placeholders, not fabricated results):

| ID | Test | Command / fixture | Expected outcome | Actual outcome | Status | Evidence |
|---|---|---|---|---|---|---|
| T01 | CPU arithmetic | synthetic snapshots | 80.0% | Not run | PENDING | — |
| T02 | Live RAM check | `free -m` + monitor | Comparable values | Not run | PENDING | — |

Use actual dates, environment, commit hash if available, and PASS/FAIL/PENDING/SKIPPED statuses. A skipped test must have a reason.

### 12.2 Minimum acceptance test matrix

| ID | Area | Test and expected outcome |
|---|---|---|
| T01 | CPU formula | Synthetic two-snapshot data yields expected percent; guest not double counted |
| T02 | CPU edge cases | First reading, zero delta, counter regression and malformed input return unavailable without crash |
| T03 | Live CPU | Similar readings to `top` over comparable intervals; differences explained |
| T04 | Memory | Known meminfo fixture gives correct total/available/used; compare live against `free` |
| T05 | Swap | Known fixture gives correct usage; zero swap total displays disabled and produces no alert |
| T06 | Disk | Correct block arithmetic and reserved capacity; live `df -B1 /` comparison; invalid path safe |
| T07 | Uptime | Matches `/proc/uptime` or `uptime` within timing/format differences |
| T08 | Proc parsing | Correct PID, name including spaces/parentheses, state, tick values and start time |
| T09 | Process rates | Known tick delta and elapsed time give expected CPU%; correct RSS/RAM calculation |
| T10 | Process lifecycle | New process N/A CPU; disappearance and PID reuse handled; repeated scans stable |
| T11 | Sorting | Highest CPU/RSS selected, N/A last, tie behavior and empty/fewer-than-five records correct |
| T12 | Live processes | Visible PIDs/name/state and top RSS comparable to `ps`; CPU comparable to `top` |
| T13 | Alerts | Isolated spikes not logged; correct persistence; equality at warning/critical threshold |
| T14 | Alert transitions | Direct critical, escalation, downgrade, recovery, invalid readings and duplicate suppression |
| T15 | Multiple resources | Alert state independent per resource; disabled swap ignored |
| T16 | Config | Valid config/default/override precedence; invalid fields/ranges rejected |
| T17 | Logging | Timestamp and transition correct; append behavior; process context; unwritable path handled |
| T18 | Live CPU load | Controlled load triggers actual warning after persistence; relevant process identified when possible |
| T19 | Recovery | Load stops and usage drops below threshold; recovery event appears once |
| T20 | UI | Live refresh, readable output, bars, sorting and no fake data; plain mode no terminal escapes |
| T21 | CLI | Help, finite samples, overrides, invalid options/nonzero status behave as documented |
| T22 | Shutdown | Ctrl+C and optional SIGTERM end cleanly; resources freed; terminal restored |
| T23 | Overhead | Monitor sleeps, does not busy-spin; measured CPU/RAM overhead documented if available |
| T24 | Safety | No automatic process termination, no root required, failures degrade gracefully |
| T25 | System calls | `strace` shows relevant actual calls and paths; excerpt included in docs |
| T26 | Reproducibility | Fresh clone builds/tests/runs using documented commands |
| T27 | Submission | Required report PDF opens, diagrams readable, repository link accessible as confirmed |

### 12.3 Safe real-world alert demonstration

Run the monitor inside the Ubuntu VM, not on a critical production computer. In terminal A:

```bash
./resource_monitor
```

In terminal B, if `stress-ng` is installed and the student approves the workload:

```bash
stress-ng --cpu 1 --timeout 15s
```

This loads one CPU worker for a bounded duration. On a multicore VM one worker may consume only a fraction of total CPU capacity. Determine normal baseline and available logical CPUs, then use a temporary ignored config with an appropriate warning/critical threshold and persistence if needed. Avoid deliberately maxing out all cores if a lower demo threshold is adequate.

For example, copy the default config to `config/demo.local.conf`, choose a reasonable CPU warning threshold above observed idle baseline but below observed controlled-load usage, keep critical higher than warning, and run:

```bash
./resource_monitor --config config/demo.local.conf
```

Observe the top CPU consumer, wait for configured persistence, inspect the real event log, then allow `stress-ng` to finish naturally and observe recovery. Use a fresh temporary log path for the rehearsal if needed. Do not delete the student's real log. Revert to normal config afterward. If `stress-ng` is unavailable, use deterministic tests to demonstrate logic and clearly label live verification as pending rather than inventing results.

For RAM, disk and swap demonstrations, use deterministic fixtures and temporary safe thresholds. **Never exhaust RAM, fill the disk, disable host safeguards or run uncontrolled stress workloads.** Disabled swap cannot produce a genuine swap alert and should be shown as N/A.

```bash
# Inspect log after actual demonstration:
tail -n 10 logs/alerts.log
```

### 12.4 System-call evidence with strace

After finite sample mode is implemented:

```bash
strace -o /tmp/resource-monitor-strace.txt \
  -e trace=open,openat,read,close,write,sysinfo,statfs,getdents64,nanosleep,clock_nanosleep,rt_sigaction,clock_gettime \
  ./resource_monitor --samples 2 --plain
```

Use a unique temporary output path (`mktemp`) if the named path may already exist. On a different Linux architecture or `strace` version, adjust unsupported syscall names and document the actual command. The filtered trace may contain loader calls and many per-process reads; select relevant excerpts showing `/proc/stat`, `/proc/meminfo`, directory enumeration, `statfs`, sleep, uptime and log writes (the latter only during a real alert transition). A vDSO-backed time call may not appear in the trace. Do not assert every listed syscall is visible in every run.

For a live alert trace, run an approved controlled workload concurrently and choose sufficient samples for persistence; avoid tracing indefinitely. Store sanitized excerpts in `tests/test_results.md` or `docs/`, not huge raw traces with unrelated process details.

### 12.5 Fresh clone verification

From a separate new temporary directory, clone the actual repository (or a local clone of the committed baseline before publishing):

```bash
git clone https://github.com/YOUR_USERNAME/OS_System_Resource_Monitor.git
cd OS_System_Resource_Monitor
make
make test
./resource_monitor --samples 3 --plain
```

Replace the URL with the actual remote. Verify the expected report and config exist, and no manual file edits or root access are required for normal execution. Verify `make clean` followed by `make` again. Do not clone into the existing project or delete the existing repository.

---

## 13. Project Report Requirements and Structure

The report must be in the GitHub repository, ideally `docs/Project_Report.pdf` with an editable source. Target approximately 12–18 pages if useful for the content, but the instructor did not mandate a page count. Prioritize correct implementation evidence and readability over length.

| Section | Content |
|---|---|
| 1. Title page (mandatory) | University, course CS311 Operating Systems, project title, instructor, actual team names/IDs, semester and date |
| 2. Abstract | Brief summary of the problem, method, unique feature and actual result |
| 3. Introduction (mandatory) | Why monitoring system resources matters |
| 4. Problem statement | Resource contention and practical monitoring needs |
| 5. Objectives | Concrete implemented project goals |
| 6. Operating Systems concepts | Course concept mapping with explanations from Section 6 |
| 7. Tools and technologies | C, Ubuntu, GCC, Make, Git, procfs, system-call interfaces, strace |
| 8. System architecture (mandatory diagram) | User/kernel boundary and actual module interactions |
| 9. Program flowchart (mandatory diagram) | Initialization, sampling, calculations, alerts, render, loop, cleanup |
| 10. System calls and functions | Source-level APIs, observed kernel names, arguments/return values and error handling |
| 11. Implementation | Each real module, key data structures, calculations, parsing and decisions; avoid dumping entire source |
| 12. Unique function (mandatory) | Persistent threshold state machine, process context, logs, recovery and rationale |
| 13. Testing and results | Actual test matrix, comparison outputs, trace evidence and limitations |
| 14. Execution instructions (mandatory) | Exact dependency, clone, build, run, config, test, clean and trace commands |
| 15. Screenshots | Actual dashboard, alert, recovery/log, and relevant trace/build evidence with captions |
| 16. Team contributions | Real responsibilities and contributions; no manufactured authorship |
| 17. Limitations and future work | Linux dependence, snapshot timing, process permissions/churn, RSS sharing, root filesystem scope, rule-based alerts, optional features |
| 18. Conclusion | What was actually achieved and lessons about OS resource management |
| 19. References | Original course handout as appropriate, actual Linux documentation and resources consulted |

**Report quality rules:**

- Use basic, technically accurate English suitable for an undergraduate OS course. Preserve keywords such as kernel, system call, file descriptor, CPU scheduling, procfs, virtual memory, PID, RSS, signal and filesystem.
- Diagram labels must match the actual function names or clearly identify conceptual components; include readable captions.
- Use real measured outputs and clearly distinguish synthetic test examples, proposed designs and live evidence. Do not fabricate a screenshot or state that all tests pass without evidence.
- Explain the distinction between CPU aggregate and per-process percentage, memory availability, swap, disk capacity vs I/O utilization, and user-space vs kernel-space.
- Cite relevant Linux documentation, for example local man pages: `man 5 proc_stat`, `man 5 proc_meminfo`, `man 5 proc_pid_stat`, `man 5 proc_pid_status`, `man 2 open`, `man 2 read`, `man 2 write`, `man 2 sysinfo`, `man 3 statvfs`, `man 3 readdir`, `man 2 nanosleep`, `man 2 sigaction`, `man 1 strace`. Man-page names can vary by installed version; verify actual references before inclusion. Online Linux man pages at https://man7.org/linux/man-pages/ and kernel docs at https://docs.kernel.org/ are useful starting points, not a claim that a specific page has already been consulted.
- Do not include unnecessary personal paths, full process command lines, raw personal logs, or confidential instructor/student data beyond required approved title-page information.
- When actual team/instructor details are missing, retain explicit placeholders and mark report finalization pending. The student should verify whether public sharing of personal identifiers is permitted; private repository access may be appropriate.

---

## 14. README Minimum Content and User Commands

The final README should allow a new user to build and understand the project without assistance. Include:

1. Project title, objective and OS concepts.
2. Actual implemented features and one short screenshot (real only) or textual example.
3. Requirements (Ubuntu Linux, GCC, Make; Git for cloning; strace/stress-ng optional for verification).
4. Installation and compilation.
5. CLI usage, configuration defaults and precedence.
6. Explanation of unique persistent alerts, logging and process metrics conventions.
7. Directory structure and architecture summary.
8. Testing, syscall tracing and safe demo instructions.
9. Limitations, report link, and team information where appropriate.

Example final command sequence (adjust to actual project):

```bash
# Dependencies (only when needed and authorized)
sudo apt update
sudo apt install build-essential git strace

# Clone with actual repository URL
git clone https://github.com/YOUR_USERNAME/OS_System_Resource_Monitor.git
cd OS_System_Resource_Monitor

make
./resource_monitor
./resource_monitor --help
./resource_monitor --config config/thresholds.conf
./resource_monitor --samples 3 --plain
make test
make clean
```

The project must not rely on an undocumented absolute path or private local file. Normal execution requires no root. If the program resolves the default config/log relative to its working directory, explicitly instruct users to run from the repository root.

---

## 15. Final Demonstration Strategy

Proposed 5–7 minute presentation, adjustable to the instructor's allotted time. Rehearse on the actual demonstration machine before the viva.

| Approx. time | Action | What to explain |
|---|---|---|
| 30s | Introduce problem and objective | Limited shared resources and monitoring |
| 45s | Show architecture diagram | User space, kernel space, procfs and system calls |
| 30s | Compile and run | `make`, `./resource_monitor`, no root needed |
| 45s | Show live dashboard | CPU, memory, swap, disk, uptime and processes |
| 90s | Demonstrate unique feature | Controlled CPU load, persistence, top process, warning and recovery |
| 45s | Show syscall trace | Real `openat`/`read`/`close`, directory and filesystem interfaces, sleep |
| 45s | Show log and repository | Timestamped transitions, source modules, tests, report, authentic contributions |

Allow extra time for questions or a slow demo environment. Use a prepared temporary demo config (not hidden fake metrics) and actual measured baseline. A controlled worker may not be the top process under every workload; explain observations rather than asserting a preselected PID/name. Have trace excerpts, screenshots and the report available as backups. Keep the default config unchanged.

Suggested demo preparation checklist:

- [ ] Build and run from the same machine/environment used in the demo.
- [ ] Verify the monitor works without internet and without root privileges.
- [ ] Confirm the warning threshold and load duration reliably produce a real transition in this VM.
- [ ] Confirm log path is writable, use a temporary rehearsal log if needed.
- [ ] Rehearse recovery, Ctrl+C and plain output.
- [ ] Prepare a short actual syscall trace and reference comparisons.
- [ ] Open GitHub repository/report and verify access.
- [ ] Each team member can explain the full architecture and their own work.

---

## 16. Viva Preparation Guide

Generate final `docs/viva_notes.md` from this section plus actual code. For each important question, add the relevant real source file/function, explain the idea in simple language, and include a short example where appropriate. Do not memorize inaccurate claims about features not implemented.

| Likely question | Expected answer concept |
|---|---|
| Why did you select this project? | Observe real OS resource management and detect sustained bottlenecks |
| Why C rather than Python/psutil? | Direct visibility of low-level interfaces, parsing, file descriptors and error handling |
| What is a system call? | Interface through which a user-space program requests kernel services |
| Have you implemented a new system call? | Baseline invokes existing Linux interfaces; no kernel patch or new syscall |
| What is user mode vs kernel mode? | Different privilege levels; kernel manages protected resources |
| Is a system call always a process context switch? | No; privilege transition is not necessarily scheduler switching processes |
| What is `/proc`? | Virtual filesystem exposing dynamic kernel and process information |
| Is `/proc` a regular disk file? | Its dynamic resource information is supplied by the kernel |
| What is a file descriptor? | Integer handle identifying an open file or other I/O resource |
| How do `open`, `read`, `close` work? | Obtain descriptor, transfer bytes, release descriptor; check return values |
| Why can `strace` show `openat` instead of `open`? | C library may implement one API using another kernel interface |
| Why two CPU samples? | Counters accumulate; interval deltas reveal recent utilization |
| What are idle and I/O-wait time? | Accounting categories; explain the monitor's chosen idle-like convention |
| How is multicore CPU usage represented? | Aggregate 0–100%; process convention 100% per logical CPU if chosen |
| Why not add guest time again? | Already included in other CPU counters |
| What is CPU scheduling? | Kernel chooses runnable tasks to execute; monitor observes accounting, not scheduler policy |
| What is a PID? | Process identifier; may be reused after process exit |
| How do you handle PID reuse? | Match PID and start time across snapshots |
| Why can process names complicate parsing? | `/proc/PID/stat` contains parenthesized names that can contain spaces/parentheses |
| What is a process state? | Running/runnable, sleeping, stopped, zombie and other states |
| What is a zombie? | Exited process whose parent has not collected exit status |
| What happens if a process exits during the scan? | Kernel file may disappear; handle expected failure and skip/mark unavailable |
| What is virtual memory? | Per-process virtual address-space abstraction; not simply swap |
| What is swap? | Storage available for moving memory pages out of physical RAM |
| Why use `MemAvailable` rather than `MemFree`? | Reclaimable memory can be available even when not literally free |
| What is RSS? | Resident memory estimate; may include shared pages |
| Why not sum all process RSS to get exact RAM usage? | Shared pages can be counted more than once |
| How is disk capacity obtained? | `statvfs` gives filesystem block counts and sizes; distinguish reserved blocks |
| Does disk usage mean disk I/O speed? | No, this baseline measures occupied filesystem capacity |
| What is `nanosleep()` for? | Suspend monitor between samples and avoid busy-waiting |
| Why monotonic time? | Measure elapsed intervals without being affected by wall-clock changes |
| How does Ctrl+C work? | SIGINT handler sets a stop flag; main loop cleans up safely |
| Why not call complex functions inside the signal handler? | Async-signal safety and shared-state concerns |
| What is unique about the project? | Configurable persistent alerts, top-consumer context, logging and recovery |
| Why require consecutive samples? | Filter short spikes and avoid repeated nuisance alerts |
| Is the alert system AI? | No, deterministic thresholds and state transitions |
| Does a top consumer prove the cause of high utilization? | No, it is useful context, not definitive causation |
| Why avoid automatic process termination? | Monitoring is safer; process control is outside baseline scope |
| How are duplicate log events prevented? | Log transitions, not every refresh |
| What happens when a log write fails? | Report error, continue monitoring and show active alert |
| Why use separate modules and headers? | Maintainability, independent testing, teamwork and clear responsibilities |
| How was accuracy checked? | Unit fixtures and live comparisons with reference Linux tools |
| Why do results differ from `ps` or `top`? | Timing, rounding and percentage conventions may differ |
| What does `strace` demonstrate? | Actual kernel calls performed by the running process |
| What limitations remain? | Linux-specific data, sampling delay, process visibility, RSS limitations, monitored filesystem scope |

Each member should be able to walk through the complete control flow from kernel data acquisition to display and logging; explain at least one calculation by hand; demonstrate at least one actual test; and discuss a real error handling case.

---

## 17. Final Checklist / Definition of Done

### Instructor mandatory requirements

- [ ] Team has no more than three members.
- [ ] Project title registered in selection sheet and scope accepted by instructor.
- [ ] Current semester dates confirmed (original PDF labelled Fall 2025).
- [ ] GitHub repository named `OS_System_Resource_Monitor`.
- [ ] Complete actual source code in repository.
- [ ] Completed project report PDF in repository.
- [ ] Report title page contains real course and team details.
- [ ] Report includes introduction to problem.
- [ ] Report explains actual unique function.
- [ ] Report includes readable diagram showing actual system-call/function-call flow.
- [ ] Report lists tested compilation and execution commands.
- [ ] Repository link accessible to instructor and actually submitted by student.

### Core technical implementation

- [ ] Aggregate CPU monitoring with valid interval calculation.
- [ ] RAM and swap monitoring, including disabled swap behavior.
- [ ] Disk/filesystem capacity monitoring.
- [ ] Uptime and clearly defined visible process count.
- [ ] Real process enumeration, states, CPU and RAM usage.
- [ ] Correct top resource consumers and sorting.
- [ ] Live terminal dashboard with configurable refresh.
- [ ] Configurable persistent warning/critical alerts.
- [ ] Process context for CPU/RAM alerts, accurate resource context for others.
- [ ] Timestamped alert, escalation/downgrade and recovery logs; duplicate suppression.
- [ ] Error handling, process churn and graceful signal shutdown.
- [ ] No unnecessary root requirement or kernel changes.
- [ ] Actual system-call behavior verified with `strace`.

### Reproducibility, quality and viva

- [ ] Makefile clean build and actual tests succeed.
- [ ] Test matrix contains honest actual outcomes and limitations.
- [ ] Reference utility comparisons documented with appropriate conventions.
- [ ] Fresh clone tested on Linux with documented commands.
- [ ] README current and accurate.
- [ ] Diagrams match implementation.
- [ ] Real, sanitized screenshots and relevant trace evidence included.
- [ ] Generated binaries, logs, secrets and unrelated files excluded from Git.
- [ ] Real team contributions recorded; no fabricated history.
- [ ] Demonstration rehearsed, alert/recovery verified safely.
- [ ] All members understand actual code and are prepared for viva.
- [ ] Final progress tracker updated with pending issues, if any.

A complete implementation should address all requirements in the provided handout, but **no specific grade can be guaranteed** without the instructor's full grading rubric and assessment.

---

## 18. Prompt Templates for the Student to Use with Codex

### Start the project

```text
Read OS_System_Resource_Monitor_CODEX_ROADMAP.md in full. It is the master specification for my CS311 Operating Systems semester project. Follow its working contract. Inspect my current environment and repository, initialize the progress tracker, and implement Phase 1 only. Do not skip acceptance tests, invent results, modify my kernel, install packages with sudo, or publish/push without permission. Explain your important decisions in simple English and stop at the phase checkpoint with actual evidence and the next steps.
```

### Continue after a checkpoint

```text
Read ROADMAP.md and PROJECT_PROGRESS.md and inspect the current Git state. Resume the first incomplete phase or start the next approved phase. Work through its tasks systematically, run its acceptance tests, update the tracker and test evidence, and explain the important OS concepts and code. Do not repeat completed work or skip outstanding verification. Stop at the next checkpoint.
```

### Diagnose a failure without disrupting the project

```text
Use ROADMAP.md, PROJECT_PROGRESS.md, the actual code and the error output to diagnose this issue. Explain the root cause in basic English. Make the smallest safe fix, run the relevant tests and regressions, and document the result. Do not rewrite unrelated modules or mark a test passed unless it actually passed.
```

### Run multiple phases with controlled checkpoints (optional)

```text
I approve proceeding through phases [insert phase range] of ROADMAP.md in order. For each phase, implement its required tasks, run actual tests, and record a separate checkpoint in PROJECT_PROGRESS.md before advancing. Stop if a required acceptance test fails and cannot be resolved or if elevated privileges, destructive changes, external publishing, instructor confirmation or other explicit approval is needed. Keep all unimplemented features and unrun tests clearly marked.
```

### Final audit before submission

```text
Audit the project against ROADMAP.md, the original instructor requirements and the final checklist. Inspect the real code, tests, Git status, README, report PDF, diagrams and demo notes. Run safe reproducibility tests where available. Identify missing or inaccurate claims, fix what can be verified, and give me a requirement-by-requirement readiness report with actual evidence and any student-only tasks still pending. Do not claim the project has been submitted or guarantee a grade.
```

---

## 19. Planning Assumptions and Decisions to Verify

This roadmap preserves the previous project plan and adds concrete implementation contracts, acceptance tests, phase checkpoints and error-handling details to make it suitable for Codex. The following are proposed choices rather than instructor-mandated requirements:

- C on Ubuntu, a terminal dashboard, procfs/existing system calls, Makefile, modular layout and rule-based persistent alerts.
- Default warning/critical thresholds and a five-consecutive-sample persistence rule; exact thresholds can be tuned with a documented config.
- One-logical-CPU convention for process percentages, `df`-style filesystem percentage, single-threaded baseline, signal shutdown, and CLI options for testability.
- Suggested schedule, report length, team division, Git commit messages and optional improvements.
- No custom kernel syscall in the baseline, pending instructor confirmation if needed.

The original PDF is labelled Fall 2025; confirm current dates. There is no detailed numerical grading rubric in the supplied PDF. No code, test run, GitHub repository or report is generated by this roadmap alone. Codex must verify the actual environment and implementation as development proceeds. The student's own understanding, accurate evidence, and instructor's evaluation remain essential.

**End of master roadmap. Begin Phase 1 when the student gives the instruction.**
