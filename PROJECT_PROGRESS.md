# Project progress

| Phase | Status | Evidence |
|---|---|---|
| 1. Environment, repository and project foundation | COMPLETE | [Ubuntu checks](tests/test_results.md) |
| 2. Core resource metrics | COMPLETE | [T01–T07 metrics and live checks](tests/test_results.md#phase-2-test-evidence) |
| 3. Process monitoring | COMPLETE | [T08–T12](tests/test_results.md#phase-3-test-evidence) |
| 4. Persistent alerts | COMPLETE | [T13–T19](tests/test_results.md#phase-4-test-evidence) |
| 5. Dashboard and integration | COMPLETE | [Dashboard tests](tests/test_results.md#phase-5-test-evidence) |
| 6. Testing, report, demo and submission | PARTIALLY COMPLETE | [WSL results](tests/test_results.md#phase-6-test-evidence) and [published report](docs/Project_Report.pdf). Instructor access and submission pending |
| 7. Optional enhancements | NOT STARTED | Requires separate approval |

## Current task

Phase 6 published to private main. Awaiting final course confirmations and submission.
Ubuntu WSL is the confirmed development target.
No Hyper-V verification is required for this setup.

## Git baseline — 2026-12-19

Connected [origin](https://github.com/jonzib001/OS_System_Resource_Monitor)
on branch `main`. The repository was private and empty at connection.
The following commits group existing work by topic after Phase 4.
Earlier checkpoint Git notes describe the state at each review. Their
proposed staging commands are historical and no longer needed.

| Commit | Contents |
|---|---|
| `1c90fb3` | Roadmap, log directory and Git exclusions |
| `efb2167` | Core resource modules and tests |
| `827f3c5` | Process monitoring and ranking tests |
| `a7f1a0e` | Configuration, alerts, build and executable integration |

The first complete build is `a7f1a0e`. A clean local clone in Ubuntu WSL
passed all seven suites and a one-sample smoke test. See the
[verification record](tests/test_results.md#git-baseline-verification).

## Decisions and environment — 2026-12-19

The Windows 10 host (build 19045, PowerShell 7.7.0, Git 2.54.0) had only
the master roadmap in this directory. No parent repository, code, AGENTS.md
or handout was present. Initialized a local main branch with `git init -b main`.
Git identity keys are configured. No remote was supplied.

`wsl -l -v` identified Ubuntu-24.04 on WSL 2. `Get-VM` was denied and no
authorized SSH destination was identified. Use WSL for Linux development.
Repeat verification on Hyper-V if it is the demonstration target.

Ubuntu 24.04.1 LTS, Bash, x86_64 Linux 6.18.58.1 on WSL 2, GNU Make 4.3
and Git 2.43.0. GCC and strace were initially missing. With student approval
ran `apt-get update` and `apt-get install -y --no-remove build-essential strace`
as root in Ubuntu. GCC 13.3.0 and strace 6.8 verified. Builds ran as UID 1000.
Added .gitattributes to keep Linux source and Makefile line endings consistent
on Windows. The original specification remains unchanged.

## Phase checkpoint — 2026-12-19

**Phase 1 — Environment, repository and project foundation · COMPLETE**

- **Goal and implementation** — Establish a repeatable build with a starter that prints its status and exits.
- **Files created** — README.md (includes registration text), ROADMAP.md (verified copy),
  PROJECT_PROGRESS.md, .gitignore, .gitattributes, Makefile, src/main.c,
  logs/.gitkeep and tests/test_results.md.
- **OS concepts** — User-space execution, standard output and process exit status.
- **How it works** — GCC compiles main.c to an object and links an executable.
  The shell starts the program. main uses puts and checks fflush so even a
  delayed output error can be reported to the shell.
- **Reproduce** — From the project folder in PowerShell run `wsl -d Ubuntu-24.04`.
  In Bash run `make && ./resource_monitor && make clean && make && ./resource_monitor`.
  See the [test record](tests/test_results.md) for Git and environment commands.
- **Actual outcomes** — After correcting the WSL invocation, both builds had no
  warnings and both runs exited 0. Cleanup, ignored paths and output error handling passed.
- **Pending tests** — No outstanding WSL starter checks. Repeat on the demo VM if different.
  No make test target yet. Metric unit tests begin in Phase 2.
- **Limitations** — Starter only. Handout requirements reviewed via roadmap section 1.
  The PDF was unavailable for independent comparison. The final GitHub repository
  must include code and a report with a title page, introduction, unique feature,
  call diagram and execution commands. Confirm the December 4 and December 22/23
  dates before relying on them.
- **Git** — Local main initialized. First commit proposed below, awaiting authorization.
  No remote, publication or push.
- **Viva** — Explain why compiling differs from running, how headers describe library
  functions, why exit status matters and how the Windows host differs from Linux.
  The planned monitor uses existing kernel interfaces. No new syscall was added.
- **Next** — After review, Phase 2A starts with bounded file reads and two CPU snapshots.

### Proposed Git checkpoint

Run from the repository root after reviewing the files. Keep the original
roadmap and its required copy together.

```bash
git add .gitattributes .gitignore Makefile README.md OS_System_Resource_Monitor_CODEX_ROADMAP.md ROADMAP.md PROJECT_PROGRESS.md src/main.c logs/.gitkeep tests/test_results.md
git diff --cached --stat
git commit -m "chore: initialize resource monitor project"
```

## Phase checkpoint — 2026-12-19

**Phase 2 — Core System Resource Monitoring · COMPLETE**

- **Goal and implementation** — One plain-text sample of aggregate CPU, RAM,
  swap, root filesystem capacity and Linux uptime.
- **Files** — Added utils, cpu, memory, disk and system_info under src/ and
  include/. Added tests/test_cpu.c, test_memory.c, test_disk.c and test_system_info.c
  under tests/. Updated src/main.c, Makefile, README.md, tests/test_results.md
  and PROJECT_PROGRESS.md.
- **OS concepts** — procfs, file descriptors, scheduler accounting, reclaimable
  memory, swap, reserved blocks, sleeping and the user/kernel boundary.
- **How it works** — Read CPU counters, sleep one second, subtract the first
  snapshot from the second, then collect memory, disk and uptime. Each module
  checks its input before printing a value. Invalid readings show N/A.
- **Reproduce** — In Ubuntu WSL from the folder containing Makefile run
  `make clean && make && make test && ./resource_monitor`. See the
  [test record](tests/test_results.md#phase-2-test-evidence) for all reference commands.
- **Results** — Clean build without warnings, all four suites passed, ordinary
  user run successful. CPU 0.7% vs top 0.9%, RAM 460.7 vs 460 MiB, swap 0 of
  2048 MiB, disk 1.01% vs df rounded up to 2%, uptime 683 vs 682.89 seconds.
  Trace confirmed closure of all three procfs descriptors.
- **Pending and limitations** — No outstanding Phase 2 acceptance checks.
  Swap disabled was tested with a fixture. The live WSL system had swap enabled.
  Read interruption was not injected. Snapshots are sequential and cover Linux
  only. No process table, alerts or dashboard yet.
- **Git** — No commits or remote. The Phase 1 commands above describe the old
  starter and should not be used alone for the current tree. For the current
  combined working tree review `git status --short --branch -uall`, then when
  authorized use the commands below. Proposed Phase 2 message follows the roadmap.
- **Viva** — Explain why CPU needs a time interval, why available RAM differs
  from free RAM, and why filesystem space reserved for privileged use matters.
  The C calls open, nanosleep and statvfs appeared as openat, clock_nanosleep
  and statfs on this system.
- **Next** — Phase 3 process monitoring awaits student approval. It builds on
  the bounded reader, RAM total and interval sampling.

```bash
git add .gitattributes .gitignore Makefile README.md OS_System_Resource_Monitor_CODEX_ROADMAP.md ROADMAP.md PROJECT_PROGRESS.md src include tests logs/.gitkeep
git diff --cached --stat
git commit -m "feat: collect CPU memory swap disk and uptime metrics"
```

## Phase checkpoint — 2026-12-19

**Phase 3 — Process Monitoring and Top Resource Consumers · COMPLETE**

- **Goal and implementation** — Count readable process records and show up to
  five CPU and five RSS leaders alongside the system sample.
- **Files** — Added include/process.h, src/process.c and tests/test_process.c.
  Updated src/main.c, Makefile, README.md, tests/test_results.md and this tracker.
- **OS concepts** — Process lifetime, PID reuse, states, scheduling ticks,
  resident memory, directory streams and monotonic elapsed time.
- **How it works** — Scan procfs twice around the existing sleep. Use one stat
  file per PID for CPU and RSS to avoid combining separate reads. Match by
  PID and start time. Keep independent top-five lists and release both arrays.
- **Reproduce** — In Ubuntu WSL run `make clean && make && make test && ./resource_monitor`
  from the repository root. [Reference commands and measured results](tests/test_results.md#phase-3-test-evidence).
- **Results** — All five suites passed, including three additional runs of the
  process suite. No build warnings or sanitizer diagnostics. T08–T12 passed.
  Same RSS order as ps. Active process 6.9% vs 6.0% in top.
- **Pending and limitations** — No required Phase 3 tests outstanding. PID reuse
  and 200% CPU tested with fixtures. Live permission denial and allocation failure
  were not injected. RSS estimates can differ across sources. Sequential reads
  can miss short-lived processes. A scan exceeding 1,048,576 records is unavailable.
- **Git** — No commits, remote or push. Earlier proposed commands describe
  historical checkpoints. The current tree includes all three phases.
  Proposed message and commands for review before committing follow below.
- **Viva** — A process gets 100% for one logical CPU. RSS can include shared
  pages. New PIDs show CPU N/A until a matching second observation.
- **Next** — Phase 4 requires student approval. It will use the validated
  system readings and independent rankings for persistent alerts and logging.

```bash
git status --short --branch -uall
git add .gitattributes .gitignore Makefile README.md OS_System_Resource_Monitor_CODEX_ROADMAP.md ROADMAP.md PROJECT_PROGRESS.md src include tests logs/.gitkeep
git diff --cached --stat
git commit -m "feat: enumerate processes and calculate resource usage"
```

## Phase checkpoint — 2026-12-19

**Phase 4 — Configurable Persistent Alerts and Logging · COMPLETE**

- **Goal and implementation** — Detect sustained CPU, RAM, disk and swap
  usage. Show state changes and append timestamped events with context.
- **Files** — Added config/thresholds.conf, include/config.h, include/alerts.h,
  src/config.c, src/alerts.c, tests/test_config.c and tests/test_alerts.c.
  Updated src/main.c, include/process.h, src/process.c, tests/test_process.c,
  Makefile, README.md, tests/test_results.md and PROJECT_PROGRESS.md.
- **OS concepts** — File descriptors, append mode, permissions, partial and
  interrupted writes, wall-clock timestamps and monotonic process timing.
- **How it works** — Each resource has a warning counter, critical counter and
  severity. Five consecutive high readings confirm a new level. A valid drop
  lowers the level immediately. Missing data breaks the streak and leaves an
  active state unverified. Only transitions attempt a log append.
- **Decisions** — A finite plain-text loop defaults to ten updates. Added
  --config, --interval, --samples and --help for reproducible Phase 4 testing.
  Tables now use top_count (1–50). No dashboard or custom shutdown handling yet.
  Installed stress-ng in WSL and ran one bounded worker with student approval.
- **Reproduce** — In Ubuntu WSL from the repository root run
  `make clean && make && make test && ./resource_monitor --samples 10`.
  [Test commands and observations](tests/test_results.md#phase-4-test-evidence)
  include the separate temporary configuration and approved live workload.
- **Actual results** — Warning-free build, seven suites passed. With a temporary
  10% CPU threshold, sample 8 triggered at 25.00% and identified stress-ng-cpu.
  Sample 19 recovered at 1.50%. Exactly two log records. An invalid log destination
  showed an error without suppressing the active RAM warning or stopping output.
- **Pending and limitations** — All Phase 4 checks passed. Disabled swap,
  critical escalation and downgrade were tested with fixtures. No real disk
  filling or RAM exhaustion. State resets on restart. Failed events are not
  retried. The log directory must exist. The regular CPU warning remains 80%.
- **Git** — Local main remains uncommitted without a remote. Ignore checks
  covered binaries, logs and local demo files. Proposed commands below include
  all four phases because earlier checkpoints were never committed.
- **Viva** — Persistence filters spikes. Comparing old and new severity prevents
  duplicate entries. CPU and RAM leaders are possible contributors. Disk and
  swap events carry capacity information without attributing them to a PID.
- **Next** — Phase 5 needs approval before dashboard integration and signal handling.

```bash
git status --short --branch -uall
git add .gitattributes .gitignore Makefile README.md OS_System_Resource_Monitor_CODEX_ROADMAP.md ROADMAP.md PROJECT_PROGRESS.md src include tests config/thresholds.conf logs/.gitkeep
git diff --cached --stat
git commit -m "feat: add configurable persistent alerts and event logging"
```

## Phase checkpoint — 2026-12-19

**Phase 5 — Live Dashboard, Main Loop and Integration · COMPLETE**

- **Goal and implementation** — Continuous terminal refresh with bars, a
  selectable process table, uptime, visible records, alerts and logging status.
  Implemented finite and plain output, no-color mode and clean signal shutdown.
- **Files** — Added include/dashboard.h, src/dashboard.c, tests/test_dashboard.c,
  tests/test_integration.py, docs/architecture.md and docs/flowchart.md.
  Updated .gitattributes, Makefile, include/config.h, src/config.c, src/main.c,
  tests/test_config.c, README.md, tests/test_results.md and this tracker.
- **OS concepts** — Blocking waits, signal masks, async-signal safety, terminal
  detection, output buffering, process snapshot ownership and resource cleanup.
- **How it works** — main takes baselines, waits, reads real samples, calculates
  rates, ranks processes, evaluates transitions and renders the same sample.
  A stop flag ends the loop. The final snapshot is released in normal code.
- **Decisions** — Replaced the ten-update default with continuous monitoring.
  Sorting is selected at startup. pselect allows a timed wait with an atomic
  signal-mask change. Sampling includes processing overhead. Python 3 is used
  only by the separate terminal test harness. The application remains C11.
- **Reproduce** — In Ubuntu WSL from the project root run
  `make clean && make && make test && make integration` and
  `./resource_monitor`. Press Ctrl+C after several frames. See the
  [test record](tests/test_results.md#phase-5-test-evidence) for commands.
- **Actual results** — Eight C suites and the integration target passed.
  Reproduced an interrupted output failure, added SA_RESTART and frame buffering,
  then passed ten SIGINT and two SIGTERM checks. Sanitized run completed cleanly.
  Separately approved live CPU test on four CPUs, one worker for 15 s with
  temporary 10% warning, showed 24.81% warning and 6.47% recovery. Two log entries.
- **Pending and limitations** — No required Phase 5 checks pending. PTY output
  verified in WSL. Large tables may scroll. The live worker test preceded the
  shutdown fix. Fixtures and the integrated RAM logging test were rerun after it.
- **Git** — Started clean at 0312331 on main tracking origin/main. This
  checkpoint includes the dashboard, shutdown handling, tests and diagrams.
- **Viva** — Explain why the process can sleep without missing Ctrl+C, why
  signal handlers only set a flag, and why changing the visible sort leaves
  event attribution unchanged.
- **Next** — Phase 6 requires approval before the final audit, report and demo.
  Confirm team and instructor details, scope, dates and repository access.

```bash
git log -1 --oneline --grep="feat: integrate live dashboard and graceful shutdown"
git status --short --branch
```

## Phase 6 — Final testing, report, GitHub, demo and viva · 2026-12-19

**Status — PARTIALLY COMPLETE**

- **Goal and work** — Validate the C monitor in Ubuntu WSL, reproduce it
  from GitHub and prepare a report and presentation with real evidence.
  The program and default settings required no changes.
- **Files** — Updated README.md, .gitattributes, tests/test_results.md and
  this tracker. Added tests/verify_linux.sh, docs/Project_Report.md and
  its PDF, docs/export_report.py, architecture.png and flowchart.png in
  docs/, eight terminal captures in docs/screenshots/, the
  [demo](docs/demo_script.md) and [viva notes](docs/viva_notes.md).
- **OS concepts and operation** — Linux maintains CPU counters. Subtracting
  consecutive readings gives activity over an interval. The program waits
  with pselect, samples procfs, matches PID and start time, ranks processes
  and counts consecutive high readings. Only severity changes create events.
  Signals request a clean exit. No new kernel syscall was introduced.
- **Reproduce** — In Ubuntu from the project root run
  `make clean && make && make test && make integration`,
  `bash tests/verify_linux.sh` and `./resource_monitor --samples 3 --plain`.
  The [evidence](tests/test_results.md#phase-6-test-evidence) gives the
  sanitizer, clone, trace and separately approved workload commands.
- **Results** — Eight C suites, terminal integration, sanitizer, Linux
  comparisons, failure paths and clean clone passed. The live script initially
  masked the config directory. Renaming its fixture fixed the harness.
  One 15 s worker on four CPUs produced a 23.93% warning and 2.52% recovery
  with a temporary 10% warning. Two events were saved. All 17 revised PDF pages
  rendered and were inspected. The technical demo was rehearsed in WSL.
- **Limitations and pending tests** — Comparisons use nearby time windows.
  Disabled swap and critical pressure used fixtures. Short overhead checks
  cannot exclude slow leaks. T26 passed on a fresh clone at a8e7bdf.
  T27 awaits instructor access and delivery. Rehearse the spoken demo.
- **Git** — Started clean at cb530ce on main tracking origin/main. The
  private remote clone matched. Source, headers, Makefile, config, tests
  and README were tracked. No generated executable or runtime log was tracked.
  After approval, pushed 972a7ec (tests and captures) and a8e7bdf (report and guides).
  The cloned PDF and eight screenshots matched local SHA-256 hashes.
- **Viva** — Explain why a process near 100% can use about 25% of four CPUs,
  why an isolated spike creates no log, and how an open call can appear
  as openat in strace. A leading process is a possible contributor.
- **Next** — Resolve the review items below before submission. Phase 7
  remains optional and requires separate approval after the core exit gate.

### Instructor requirement review

Checked against the supplied CS311 Project Instructions, Fall 2025.
The cover follows the supplied design reference. The contents page is numbered 1.
See the [capture guide](docs/screenshot_guide.md) for Figures 4 through 11.
Printed page 15 shows the separate student WSL session without a CPU worker.

| Requirement | Evidence or outstanding action |
|---|---|
| At most three members | Three supplied names and IDs on the cover |
| Unique project and selection sheet | Confirm title availability and team registration |
| Scope and dates | Confirm existing Linux interfaces are accepted. Reconfirm selection, submission and viva dates |
| Title and introduction | Cover and printed page 2. Miss Safia Baloch confirmed. Semester pending |
| Unique feature | Page 7 explains persistence, process context and recovery. Pages 9–10 show a live example |
| Call and flow diagrams | Pages 3–4 plus observed kernel calls on page 8 |
| Execution commands | Pages 13–14 and README |
| Code and report together | [OS_System_Resource_Monitor](https://github.com/jonzib001/OS_System_Resource_Monitor) contains the program, 17-page PDF and eight screenshots |
| Delivery and viva | Confirm instructor access and submission procedure, submit link and attend viva |

## Student and instructor confirmations

- [x] Three team members and IDs supplied.
- [ ] Instructor confirmed as Miss Safia Baloch. Confirm semester and actual contributions.
- [ ] Confirm registration of the unique title and team.
- [ ] Confirm existing Linux interfaces meet the instructor's requirements.
- [ ] Confirm current dates. The Fall 2025 handout dates are unverified for this semester.
- [ ] Verify instructor access and submit the GitHub link when ready.
