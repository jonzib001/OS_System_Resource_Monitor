# Phase 1 test evidence

2026-12-19 · Ubuntu 24.04.1 LTS on WSL 2 · GCC 13.3.0 · GNU Make 4.3 ·
uncommitted local main branch. All starter checks ran without root privileges.

Environment checks in PowerShell included `Get-Location`, `Get-ChildItem -Force`,
`git rev-parse --show-toplevel`, `wsl -l -v` and `Get-VM`. No initial repository.
WSL enumeration needed host permission. Hyper-V inventory remained inaccessible.
In Ubuntu, `pwd`, `uname -a`, `cat /etc/os-release`, `id -u`, version checks
for gcc, make, git and strace, and `ls /proc/stat /proc/meminfo /proc/uptime`
confirmed the environment described in [the tracker](../PROJECT_PROGRESS.md).
All three procfs paths existed.

The first WSL test invocation failed before Make ran. The shell interpreted
C source as shell input during checksum setup. Using `wsl -d Ubuntu-24.04 --exec /bin/bash`
with the commands passed directly to Bash resolved this. No C change was needed.

| ID | Test | Command / fixture | Expected | Actual | Status | Evidence |
|---|---|---|---|---|---|---|
| P1-01 | Build | `make` | Warning-free executable | Compiled and linked | PASS | C11, -Wall -Wextra -Wpedantic, main.o and main.d present |
| P1-02 | Start | `./resource_monitor` | Title, starter notice and success | Both lines printed | PASS | Exit 0, output below |
| P1-03 | Cleanup | `make clean` | Remove generated files only | Executable and build directory absent | PASS | SHA-256 unchanged for src/main.c, Makefile, README.md and logs/.gitkeep |
| P1-04 | Rebuild | `make && ./resource_monitor` | Same behavior | No warnings, same output | PASS | Exit 0 |
| P1-05 | Output error | `./resource_monitor >/dev/full` | Report failed write | Standard output error, No space left on device | PASS | Exit 1, simulated by Linux device |
| P1-06 | Incremental build | `make` | No redundant compilation | Nothing to be done for 'all' | PASS | No GCC invocation |
| P1-07 | Git review | `git status --short --branch`, `git diff --stat` | New main, no tracked changes | Untracked files, empty diff | PASS | No commits yet |
| P1-08 | Exclusions | `git check-ignore resource_monitor build/example.o logs/alerts.log` | All ignored | All three paths printed | PASS | `git status --ignored --short` also showed build/ and resource_monitor ignored |
| P1-09 | Specification | `Get-FileHash *ROADMAP.md` in PowerShell | Equal SHA-256 | Identical | PASS | Both begin FAC671D069898049 |

Observed stdout on both normal runs

```text
System Resource Monitor with Intelligent Resource Alerts
Phase 1 starter - monitoring is not implemented yet.
```

No `make test` target exists yet. Roadmap T01–T27 cover later phases and
were pending at that checkpoint. Hyper-V execution was not tested.

# Phase 2 test evidence

2026-12-19, run started 01:11:52 PKT, Ubuntu 24.04 on WSL 2, UID 1000,
GCC 13.3.0, local main before the first commit. Earlier incremental runs of
`make test` passed after CPU, memory and disk/uptime additions in sequence.

## Reproduce from the repository root in Ubuntu Bash

```bash
export LC_ALL=C
make clean && make
make test
cat /proc/stat | grep "^cpu "
top -b -d 1 -n 2 | grep "^%Cpu" &
job=$!
./resource_monitor
cat /proc/stat | grep "^cpu "
free -m
cat /proc/meminfo | grep -E "^(MemTotal|MemAvailable|SwapTotal|SwapFree):"
df -h /
df -B1 /
uptime
cat /proc/uptime
wait "$job"
./resource_monitor >/dev/full
echo $?
strace -e trace=openat,read,close,statfs,sysinfo,clock_nanosleep -s 0 ./resource_monitor 2>&1 | grep -E "(/proc/|close|sysinfo|statfs|clock_nanosleep|exited)"
```

| ID | Test | Command / fixture | Expected | Actual | Status | Evidence |
|---|---|---|---|---|---|---|
| P2-build | Clean build | make clean && make | No warnings | Compiled and linked without warnings | PASS | C11, Wall, Wextra, Wpedantic |
| P2-IO | Bounded reads | tests/test_cpu.c | Handle EOF, overflow, open and read errors | All assertions passed | PASS | /dev/null, /dev/zero, invalid path and directory |
| T01 | CPU arithmetic | tests/test_cpu.c | 80%, 0%, 100%, guest excluded | Matched | PASS | 100 total ticks, 20 idle-like ticks, 30 extra guest ticks ignored |
| T02 | CPU edge cases | tests/test_cpu.c | Unavailable for missing baseline, zero delta, reset, overflow or malformed text | All rejected | PASS | Includes a single counter falling while total rises |
| T03 | Live CPU | top second update | Comparable interval rate | 0.7% monitor vs 0.9% reference | PASS | Calculation below |
| T04 | Memory | tests/test_memory.c, free -m | 600 of 1000 KiB used, reject invalid fields and accept reordered keys | 60% fixture, 460.7 MiB live vs 460 MiB | PASS | Missing MemAvailable, duplicate keys and bad units rejected |
| T05 | Swap metrics | tests/test_memory.c, free -m | 75% fixture, zero total valid as disabled | 600 of 800 KiB, disabled fixture passed, live 0 of 2048 MiB | PASS | Zero total tested synthetically. Alert suppression belongs to Phase 4 |
| T06 | Filesystem | tests/test_disk.c, df -B1 / | 80% fixture, valid root, invalid path unavailable | Matched, live 1.01% | PASS | 60 used and 15 available blocks, invalid counts and overflow rejected |
| T07 | Uptime | tests/test_system_info.c, uptime, /proc/uptime | Correct formatting, handle failure, within about a second live | 683 s vs 682.89 s | PASS | 93784 s gave 1d 02:03:04. Test-only linker wrapper forced sysinfo failure |
| P2-output | Output failure | /dev/full | Report failure | Exit 1 with No space left on device | PASS | Linux simulated write error |
| P2-trace | Descriptor cleanup | filtered strace above | Procfs opens paired with closes | Three opens and three successful closes | PASS | Trace summary below |

## Live comparison notes

See [README](../README.md) for the observed program output. The two CPU
readings in the monitor span approximately one second. The second top update
reported 97.0% idle and 2.1% I/O wait, giving 100 − 97.0 − 2.1 = 0.9%.
The shell's wider /proc/stat sample had deltas of 2 user, 4 system, 456 idle
and 2 waiting ticks, giving 6 / 464 = 1.29%. The three readers start and
stop at slightly different times. A few ticks affect low usage noticeably.

free showed 7880 MiB total and 7419 MiB available. The next meminfo read
gave 8069680 and 7597924 KiB (460.7 MiB used to one decimal). Both swap
fields were 2097152 KiB. Whole MiB display explains the small differences.

df reported 269427478528 total, 2570002432 used and 253096804352 available
bytes. The ratio 100 × 2570002432 / (2570002432 + 253096804352) is about
1.0052%. df rounded up to 2%. df -h showed 251G total, 2.4G used and 236G
available. uptime showed 11 minutes, consistent with 11 minutes 23 seconds.

In a separate trace, openat returned descriptor 3 for /proc/stat twice and
/proc/meminfo once. Each close(3) returned 0. The trace also showed
clock_nanosleep, statfs("/") and sysinfo, then exit 0. This covers one
successful sample. Interrupted reads were handled in code but not forced.
T08–T27 and the alert portion of T05 remain pending for later phases.

# Phase 3 test evidence

2026-12-19, 01:37 PKT onward. Ubuntu 24.04 WSL 2, ordinary user (UID 1000),
local main before the first commit. CLK_TCK = 100 and page size = 4096 bytes.
The initial incremental build and the clean integrated build passed all five
suites without warnings. No personal command lines are stored here.

| ID | Test | Command / fixture | Expected | Actual | Status | Evidence |
|---|---|---|---|---|---|---|
| T08 | Parser | test_parser | Read fields despite nested parentheses, reject bad tokens, sanitize names | Correct PID 42, state S, ticks 80 and 20, start 12345 | PASS | Negative, overflow or unavailable RSS stayed invalid. Control bytes replaced |
| T09 | Rates | test_rates | 100 ticks in 0.5 s at 100 Hz gives 200%. 12 pages out of 192 KiB gives 25% | Both matched | PASS | Invalid timing, tick rate, RAM total and counter regression checked |
| T10 | Lifecycle | test_rates, test_exit, sleep 3 | No rate across PID reuse, no stale row after exit | New and reused PID showed invalid CPU. Child found before exit and absent after waitpid | PASS | Three extra process suite runs succeeded. Sleep exited and its directory vanished |
| T11 | Rankings | test_ranking | Descending, ties by PID, N/A last, limit five | Independent leaders 6 and 7, PID order preserved | PASS | Empty, four and seven records, zero vs invalid CPU, tied RSS |
| T12 | Live processes | ps, top and procfs below | Comparable identity, states, RSS ordering and interval CPU | Same five RSS leaders in order. Known PID 6.9% vs 6.0% | PASS | See comparisons below |
| P3-safety | Sanitizers | GCC ASan and UBSan on test_process | No memory or undefined behavior diagnostics | Suite passed without diagnostics | PASS | Leak detection enabled |

## Reproduce in Bash

```bash
getconf CLK_TCK
getconf PAGESIZE
make clean && make && make test
sleep 3 &
child=$!
cat /proc/$child/stat | cut -d " " -f1-3,14-15,22,24
cat /proc/$child/status | grep -E "^(Name|State|Pid|VmRSS):"
top -b -d 1 -n 2 | cut -c1-90 | sed -n "/^top -/,+14p" &
job=$!
./resource_monitor
ps aux | cut -c1-65 | head
ps -eo pid,comm,stat,rss --sort=-rss | head
wait "$job"
wait "$child"
test ! -d /proc/$child
for i in 1 2 3; do ./build/test_process; done
./resource_monitor
```

First scan pair produced 31 usable current records. The two top views saw
31 and 30 tasks. After the helper commands finished the next monitor run
showed 26 records. The test sleep showed state S in stat and status.
The five RSS leaders matched ps by PID and name. All five showed S, the
first letter of their ps state (ps appends extra flags).

| Process | Monitor MiB | ps KiB |
|---|---:|---:|
| unattended-upgr | 22.32 | 23280 |
| systemd-journal | 15.59 | 16408 |
| systemd | 12.57 | 13168 |
| systemd-resolve | 12.25 | 13104 |
| wsl-pro-service | 11.76 | 12352 |

For PID 1, `cat /proc/1/stat | cut -d " " -f1-3,14,15,22,24` showed
3218 pages both before and after a second comparison. That is 12872 KiB
or 12.57 MiB. `grep VmRSS /proc/1/status` and `ps -p 1 -o pid,comm,stat,rss`
gave 13168 KiB. The 296 KiB difference is present in the Linux sources.
RSS is an estimate. The monitor follows stat consistently. The cut commands
are for these known simple names only. The C parser handles spaces.

At low activity the monitor showed top at 1.0% while the second top view
showed bash at 1.0%. Several common PIDs agreed at 0.0%. One tick represents
about one percentage point over a second. A repeat also showed 1.0% for
top in the monitor without a matching nonzero leader in the reference.
To compare the same active PID throughout, a bounded top observer was sampled
by both tools using the following commands.

```bash
set -e
export LC_ALL=C
top -b -d 0.05 -n 40 >/dev/null &
observer=$!
sleep 0.2
echo observer=$observer
cat /proc/$observer/stat | cut -d " " -f1-3,14,15,22,24
top -b -d 1 -n 2 -p "$observer" | grep -E "^[ ]*$observer " | cut -c1-8,46-57,70-85 &
ref=$!
./resource_monitor
wait "$ref"
cat /proc/$observer/stat | cut -d " " -f1-3,14,15,22,24
wait "$observer"
```

The monitor ranked the observer first at 6.9%. The second reference update
gave 6.0% for the same PID. The wider shell interval enclosed eight ticks
(four user and four kernel) with unchanged start time. The readings use
slightly different windows. ps CPU averages over a longer process lifetime.

Sanitizer check from the repository root after building

```bash
san=$(mktemp build/process-check.XXXXXX)
gcc -Iinclude -D_POSIX_C_SOURCE=200809L -std=c11 -Wall -Wextra -Wpedantic -g \
    -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
    tests/test_process.c src/process.c src/utils.c -o "$san"
ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 "$san"
rm -f "$san"
```

PID reuse and multicore usage were synthetic. Live permission denial and
allocation failure were not forced. T13–T27 and swap alert checks were pending then.

# Phase 4 test evidence

2026-12-19 · Ubuntu 24.04 WSL 2 · four logical CPUs · UID 1000 · uncommitted main.
With student approval, installed stress-ng 0.17.06 in WSL using
`apt-get install -y --no-remove --no-install-recommends stress-ng` as root.
The builds, tests and workload ran as the ordinary user.

## Acceptance checks

| ID | Test | Command / fixture | Expected | Actual | Status | Evidence |
|---|---|---|---|---|---|---|
| P4-build | Clean regression | make clean && make && make test | No warnings, all suites pass | Seven passed | PASS | CPU, memory, disk, uptime, process, config, alerts |
| T13 | Persistence | test_alerts transitions | Ignore brief spikes, include equality | 100 readings at 79.9 stayed normal. 4 at 80 stayed normal. Fifth triggered warning | PASS | Low and missing readings interrupted streaks |
| T14 | Severity changes | test_alerts transitions | Log changes only, no recovery on missing data | 10 more readings at 87 caused no repeat. 79 recovered. Five at 95 entered critical. 85 downgraded. Five at 95 escalated. Below 80 recovered | PASS | Re-entry, capped counters, invalid data in both active states verified |
| T15 and T05 | Independent states and disabled swap | test_memory and test_alerts logging | Separate simultaneous events and no disabled swap alert | Three events at sample five across CPU, RAM and disk. None for the unavailable swap fixture | PASS | Zero total tested synthetically. The application excludes zero-total swap from evaluation. Live swap remained enabled |
| T16 | Configuration | test_config, integrated commands below | Defaults, overrides, errors | Valid low decimal thresholds, max bounds and CLI overrides accepted. 23 malformed fixtures, invalid CLI bounds and missing explicit file rejected | PASS | Empty working directory exercised compiled defaults. Explicit missing file returned 1 in integrated run |
| T17 | Log and error handling | test_alerts logging, directory as destination | Append only transitions, continue on failure | Five expected records, no extra line, valid timestamps, sanitized names, missing leader fallback, resource-specific context | PASS | Test wrapper interrupted first write, then limited writes to 13 bytes. New temporary file had no group or other permissions. Live error visible once while warning stayed active |
| T18 | Live load | 1 worker, 15 s | Warning after five highs | Sample 8, 25.00%, stress-ng-cpu at 101.93% | PASS | Temporary CPU warning 10%, critical 95%, persistence 5 |
| T19 | Live recovery | Worker timeout | Exactly one recovery | Sample 19, 1.50% | PASS | Two total log lines, one warning and one recovery |

The synthetic logger test appended a RAM recovery and a separate enabled-swap
record after checking the three simultaneous transitions. The separate
transition test exercised escalation, downgrade and direct critical recovery.

## Integration commands

Run in Ubuntu Bash from the project root. These checks use only temporary
destinations for induced alerts. The failed configuration is intentional.

```bash
set -eo pipefail
date -Is; id -u
make clean && make && make test
./resource_monitor --help
./resource_monitor --samples 2 | grep -E "Sample |^CPU |^  (CPU|RAM|DISK|SWAP)"
if ./resource_monitor --config /dev/null/missing; then exit 1; else echo missing-status=$?; fi
d=$(mktemp -d)
printf "ram_warning=0.01\npersistence_samples=1\ninterval_seconds=2\ntop_count=1\nlog_path=%s\n" "$d" > "$d/test.conf"
./resource_monitor --interval 1 --config "$d/test.conf" --samples 2 > "$d/out" 2> "$d/err"
cat "$d/err"; grep -E "^Sample|^CPU |^Top|^  RAM" "$d/out"
test "$(grep -c "Log error" "$d/err")" = 1
test "$(grep -c WARNING "$d/out")" = 2
test "$(grep -c "Top 1 by" "$d/out")" = 4
rm "$d/out" "$d/err" "$d/test.conf"; rmdir "$d"
echo checks-passed
```

The normal two-sample run showed all resources NORMAL. With the override,
both samples displayed one process per table and the one-second interval.
RAM transitioned to WARNING on the first sample and stayed there on the
second. The log attempt reported “Is a directory” once and the program
completed both updates successfully.

## Controlled CPU load and recovery

This was a separate approved run on the development machine starting at
01:54:19 PKT. Use only on an approved test system. The temporary threshold
was chosen between the measured idle baseline and the expected roughly 25%
aggregate usage of one worker on four CPUs. Do not run as part of make test.

```bash
set -eo pipefail
date -Is
d=$(mktemp -d)
printf "cpu_warning=10\nlog_path=%s/events.log\n" "$d" > "$d/demo.conf"
./resource_monitor --config "$d/demo.conf" --samples 22 | grep -E "^Sample |^CPU |^  CPU " &
monitor=$!
sleep 3
stress-ng --cpu 1 --timeout 15s
wait "$monitor"
cat "$d/events.log"
test "$(grep -c "CPU | NORMAL->WARNING" "$d/events.log")" = 1
test "$(grep -c "CPU | WARNING->NORMAL" "$d/events.log")" = 1
test "$(wc -l < "$d/events.log")" = 2
rm "$d/events.log" "$d/demo.conf"
rmdir "$d"
echo live-check-passed
```

| Samples | Measured aggregate CPU | Observed state |
|---|---|---|
| 1–3 | 0.0%, 0.2%, 0.2% | NORMAL |
| 4–7 | 24.2%, 25.2%, 25.0%, 24.8% | NORMAL, high count 1 through 4 |
| 8 | 25.0% | NORMAL → WARNING |
| 9–18 | 24.9–25.4% | WARNING, no repeat |
| 19 | 1.5% | WARNING → NORMAL |
| 20–22 | 0.0%, 0.2%, 0.0% | NORMAL |

The log timestamps were 01:54:28 and 01:54:39 local time (UTC+05:00).
The warning correctly identified the worker. Its measured process rate of
101.93% is on the one-logical-CPU scale. Short interval tick accounting and
timing can produce values near but slightly above 100%. Aggregate CPU uses
all four logical CPUs. The worker reported success after 15.00 seconds.
The shell verified both transition counts and total line count before
removing the temporary files. No raw process logs were added to Git.

No required Phase 4 tests remain. T20–T27 belong to later phases.

## Git baseline verification

On 2026-12-19 a temporary local clone of `a7f1a0e` in Ubuntu WSL built
successfully. All seven test programs passed. A one-sample run showed all
four resources NORMAL. Git status stayed clean. Final submission testing
remains part of Phase 6.

```bash
tmp=$(mktemp -d)
git clone --quiet --no-local . "$tmp/check"
cd "$tmp/check"
make -s
make -s test
./resource_monitor --samples 1
git status --short --branch
```

# Phase 5 test evidence

2026-12-19 · Ubuntu 24.04 WSL 2 · ordinary user (UID 1000) · four logical
CPUs · local Phase 5 changes based on 0312331. No root access needed.

## Live dashboard and recovery

The separate approved workload ran with one CPU worker for 15 seconds.
Two baseline updates both measured 0.00% aggregate CPU. A temporary file
changed cpu_warning to 10% and selected a fresh temporary log. Critical
remained 95% and persistence remained five valid samples. The normal
configuration and project log were untouched.

| Sample | Measurement | Dashboard observation |
|---|---|---|
| 1–3 | 0.25%, 0.75%, 0.25% | No active alerts |
| 4–7 | 22.92%, 25.00%, 24.43%, 24.62% | High counts 1/5 through 4/5 |
| 8 | 24.81% | Yellow NORMAL → WARNING, stress-ng-cpu at 101.85% on the per-CPU scale |
| 9–18 | Sustained high CPU | WARNING remained visible |
| 19 | 6.47% | WARNING → NORMAL and two saved events |

The PTY capture contained 22 memory-sorted frames and exactly one of each
transition. The CPU contributor was independent of the selected table.
Log times were 02:14:20 and 02:14:31 PKT. The temporary log contained
exactly two lines. The worker exited successfully after 15.00 seconds.
The temporary output, config and log were removed after assertions passed.
The following reproduces that separate test on an approved development
machine with stress-ng and script installed. It is excluded from both Make tests.

```bash
set -eo pipefail
date -Is
nproc
command -v script
./resource_monitor --samples 2 --plain | grep "^ CPU "
d=$(mktemp -d)
printf "cpu_warning=10\nlog_path=%s/events.log\n" "$d" > "$d/demo.conf"
export TERM=xterm-256color
unset NO_COLOR
script -qec "./resource_monitor --sort memory --config $d/demo.conf --samples 22" /dev/null | grep -aE "Sample | CPU   |TOP [0-9]+ BY |Saved:" > "$d/summary" &
monitor=$!
sleep 3
stress-ng --cpu 1 --timeout 15s
wait "$monitor"
grep -aE "CPU |Saved: 2" "$d/summary" | head -n 55
grep -ac "BY MEMORY" "$d/summary"
cat "$d/events.log"
test "$(grep -ac "NORMAL -> WARNING" "$d/summary")" = 1
test "$(grep -ac "WARNING -> NORMAL" "$d/summary")" = 1
test "$(grep -ac "BY MEMORY" "$d/summary")" = 22
test "$(wc -l < "$d/events.log")" = 2
grep -q "stress-ng-cpu" "$d/events.log"
rm "$d/summary" "$d/demo.conf" "$d/events.log"
rmdir "$d"
echo live-dashboard-passed
```

## Shutdown regression

The first integration run passed. A second run failed on Ctrl+C during
the third frame. An instrumented repeat interrupting memory-sorted output
confirmed exit 1 with “standard output: Interrupted system call”. The
first attempted sanitizer run did not start because that integration check
failed. The fix uses SA_RESTART and a live frame buffer. The terminal
tests now also interrupt three first frames and both SIGINT and SIGTERM
during a 60-second interval.

## Final verification after the fix

| ID | Check | Expected | Actual outcome | Status |
|---|---|---|---|---|
| Build | Clean GCC C11 build and make test | No warnings or regressions | All eight C programs passed. Dashboard fixture covered disabled swap, missing readings, recovery, unverified alert, empty scan, name truncation and bar endpoints | PASS |
| T20 | Live PTY, plain, no-color and dumb terminal | Repaint only a capable terminal. Keep status clear without color | Three redraws and balanced color resets. No-color retained clearing. Plain, dumb terminal, pipe and temporary file had no ESC bytes | PASS |
| T20 | Real alert and failure displays | Warning, recovery and visible log error | Controlled run above produced two transitions. Separate temporary RAM config kept warning and log error visible on both frames. Invalid disk path showed N/A | PASS |
| T21 | Help, counts, interval, sorting | Correct counts, descending values, configured timing | Help exited successfully. Three CPU updates took 3.05 s and three memory updates 3.08 s. Two updates at 2 s took 4.01 s. Explicit config plus memory sort succeeded | PASS |
| T21 | Invalid inputs | Diagnostic and nonzero exit | All seven cases returned 1, including nonexistent config, interval 0, negative count, unsupported sort, unknown option, missing value and repeated flag | PASS |
| T22 | Signal handling | Prompt status 0, unchanged terminal settings | Two terminal test passes. Ten SIGINT exits in 1.0–90.4 ms. Two SIGTERM exits in 1.0–1.3 ms. Includes both signals during a 60 s wait | PASS |
| T23 | Short CPU observation via wait4 | Blocking wait, low CPU time | Default three-frame runs used 0.0082 CPU seconds over 3.02 s and 0.0069 over 3.10 s. These short observations are machine-specific | PASS |
| Output | Redirect to /dev/full | Error reported, exit 1 | Simulated output failure returned 1 | PASS |
| Memory | ASan and UBSan with leak detection | Three completed memory-sorted samples | Exit 0 without sanitizer diagnostics | PASS |

The Python 3 standard-library harness runs the compiled C binary in a private
temporary working directory. It sends byte 0x03 via the PTY master to exercise
terminal-generated SIGINT. It checks terminal input settings before and after,
measures child CPU time and verifies terminal control bytes. The first clean
build used `make clean && make && make test`. Final commands from the root
after the shutdown fix were as follows.

```bash
set -eo pipefail
date -Is
make -s clean && make -s && make -s test
make integration
PYTHONDONTWRITEBYTECODE=1 PYTHONPATH=tests python3 -c "import test_integration as t; t.terminal_checks()"
./resource_monitor --config config/thresholds.conf --sort memory --samples 1 --plain | sed -n "1,11p"
if ./resource_monitor --samples 1 --plain >/dev/full; then exit 1; else echo output-error=$?; fi
san=$(mktemp build/dashboard-check.XXXXXX)
gcc -Iinclude -D_POSIX_C_SOURCE=200809L -std=c11 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie src/*.c -o "$san"
ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 "$san" --sort memory --samples 3 --plain >/dev/null
rm "$san"
echo final-checks-passed
```

The harness invokes the following acceptance cases, capturing their output
and exit codes. Its file-redirection check uses an anonymous temporary file.

```bash
./resource_monitor --help
./resource_monitor --samples 3 --plain
./resource_monitor --sort memory --samples 3 --plain
./resource_monitor --interval 2 --samples 2 --plain
./resource_monitor --samples 2 --plain > "$(mktemp)"
./resource_monitor --config /path/that/does/not/exist
./resource_monitor --interval 0
./resource_monitor   # Ctrl+C after three updates
```

Phase 5 has no outstanding acceptance cases. Final submission validation
and demonstration on the student's chosen terminal remain in Phase 6.

## Phase 6 test evidence

19 December 2026, PKT (UTC+05). Ubuntu 24.04.1 WSL2, Linux
6.18.58.1-microsoft-standard-WSL2 x86_64, four logical CPUs, UID 1000.
GCC 13.3, Make 4.3, strace 6.8. Source at cb530ce. No C changes in Phase 6.
The following commands ran from the project root. The Bash checks use
temporary files and do not start a workload.

```bash
make -s clean && make -s && make -s test
make integration
d=$(mktemp -d)
gcc -Iinclude -D_POSIX_C_SOURCE=200809L -std=c11 -Wall -Wextra -Wpedantic -g -O0 -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie src/*.c -o "$d/monitor"
ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 "$d/monitor" --samples 3 --plain --sort memory >/dev/null
bash tests/verify_linux.sh
```

Clean build without warnings. All eight C suites and the terminal harness
passed. The three-update sanitizer run completed without diagnostics.
The first live script run stopped before the overhead check because its
temporary file named `config` obstructed the default config directory.
Renamed the temporary file to `demo.conf` and repeated the whole script
successfully. This was a test setup error.

### Acceptance record

| ID | Expected behavior and method | Observation | Status |
|---|---|---|---|
| T01–02 | CPU fixtures count guest once and reject invalid intervals | Correct delta, first sample unavailable, zero change, regression and malformed cases handled | Pass |
| T03 | Compare two timed readings with top | Low activity in all three windows, calculations below | Pass |
| T04–05 | Check memory fixtures and compare free, suppress disabled swap | RAM within rounding, zero used swap live. Nonzero and disabled cases exercised with fixtures | Pass |
| T06–07 | Check reserved blocks, invalid path and uptime | df ratio matched, missing path unavailable, uptime within a second | Pass |
| T08–11 | Parse tricky names, calculate CPU/RSS and rank across churn | Fixtures covered parentheses, PID reuse, unavailable rates, ties and short lists. A live child disappeared after waitpid without breaking the scan | Pass |
| T12 | Compare visible tasks with ps and top | Same five RSS leaders in order and matching sleeping PID 1 | Pass |
| T13–15 | Require consecutive qualifying values independently | Equality, spikes, direct critical, escalation, downgrade, gaps, recovery, disabled swap and duplicate tests passed | Pass |
| T16 | Apply precedence and reject bad settings | Config suite passed. ram_warning=oops exited 1 | Pass |
| T17 | Append timestamped transitions or report write errors | Two distinct resource entries, partial/interrupted write tests passed. Denied and missing log directories each showed errors on both frames without stopping | Pass |
| T18–19 | Warn once under load then recover once | Update 8 at 23.93%, update 19 at 2.52%, two lines total | Pass |
| T20 | Refresh, sort, show unavailable values and omit escapes in plain mode | Dashboard tests and pseudo-terminal checks passed including redirected output, no color and TERM=dumb | Pass |
| T21 | Respect sample limits and interval. Reject invalid options | Three 1 s CPU and memory frames took 3.01 s per run. Two 2 s CPU frames took 4.01 s. Seven invalid invocations exited 1 | Pass |
| T22 | Interrupt promptly and preserve terminal settings | Five SIGINT exits took 11.7, 18.0, 2.7, 28.3 and 4.2 ms. SIGTERM took 7.4 ms. Terminal unchanged | Pass |
| T23 | Wait between readings and check resource stability | Ten observations below, no busy loop observed | Pass |
| T24 | Run unprivileged and tolerate failures | UID 1000, unreadable destinations and missing filesystem handled. No process termination feature | Pass |
| T25 | Observe kernel requests | Paths, descriptors, sleep and real event writes below | Pass |
| T26 | Fresh private clone builds, runs and rebuilds | Eight suites, three samples and clean rebuild passed on cb530ce and a8e7bdf | Pass |
| T27 | Open report, inspect diagrams and confirm access | Local PDF opened, text extracted and 17 revised pages inspected. GitHub link annotations verified on cover, run instructions and references. Private clone worked for current account. Published report verified. Instructor access unconfirmed | Partial |

### Live reference window

At 02:31:58–59 the script ran `top -b -d 1 -n 2` alongside one
`--sort memory --samples 1 --plain` update. Reference commands run in
sequence see slightly different instants. Values below are observations,
not fixed expected output for a later run.

- CPU read 0.00%. The second top sample had 98.9% idle and 0.0% I/O
  wait, about 1.1% busy. The wider /proc/stat window gained 408 ticks
  including 403 idle and zero extra I/O wait. Thus 100 × 5 / 408 = 1.23%.
  Even one tick matters on an almost idle machine.
- RAM read 481.9 of 7880.5 MiB (6.12%). `free -m` gave 482 used and
  7398 available of 7880. A subsequent /proc/meminfo read gave 8069680
  total and 7575876 available in KiB. Both tools showed 0 of 2048 MiB
  swap in use. Swap was enabled throughout.
- Root usage was 2.43 GiB with 235.68 GiB available. `df -B1 /` gave
  2610028544 used and 253056778240 available bytes. Dividing used by
  their sum yields 1.02%. df rounds up to 2%. `df -h /` showed 2.5G and 236G.
- Uptime was 5403 s against 5402.30 s in /proc/uptime. The kernel
  interface returns whole seconds. The script also ran `uptime`.
- Of 38 readable PIDs, the five RSS leaders matched
  `ps -eo pid,comm,stat,rss --sort=-rss` in order and state.
  Monitor MiB were 22.32, 20.31, 15.72, 12.57 and 12.25 versus
  23280, 21108, 16596, 13196 and 13104 KiB in ps. RSS estimates
  vary by kernel field and scan time. PID 1 was sleeping at 0% in
  both the monitor and top. ps CPU is generally a lifetime average.
- Ten ps observations 0.8 s apart during ten updates found state S+,
  rounded CPU 0.0% and five descriptors each. RSS rose from 2800 to
  2876 then stayed at 2884 KiB for eight observations. A separate
  integration run consumed 0.0112 CPU seconds in 3.02 elapsed seconds,
  about 0.37% of one core. This short check cannot establish long-term stability.

### Observed calls

The [script](verify_linux.sh) contains the exact strace filter and temporary
configuration. With persistence 1 and RAM, disk and swap warnings at 0.01%,
RAM and disk each warned once across two updates. Zero swap use stayed
normal. Selected trace lines are abbreviated. The descriptors are reused.

```text
openat(AT_FDCWD, "/proc/stat", O_RDONLY) = 3
read(3, "cpu  6602 6 7245 ...", 1048575) = 1269
read(3, "", 1047306) = 0
close(3) = 0
pselect6(0, NULL, NULL, NULL, {tv_sec=1, tv_nsec=0}, {sigmask=[], sigsetsize=8}) = 0 (Timeout)
openat(AT_FDCWD, "/proc/1/stat", O_RDONLY) = 4
openat(AT_FDCWD, "/proc/meminfo", O_RDONLY) = 3
openat(AT_FDCWD, "events", O_WRONLY|O_CREAT|O_APPEND|O_NONBLOCK|O_NOFOLLOW, 0600) = 3
write(3, "2026-12-19T02:32:04+0500 | RAM | NORMAL->WARNING ...", 165) = 165
```

The disk write returned all 171 bytes. Directory enumeration via readdir
produced getdents64. Other observed calls included statfs for statvfs,
sysinfo for uptime and rt_sigaction for SIGINT and SIGTERM. A time query
can use the vDSO without a visible system call. See the separate
[test and trace capture](../docs/screenshots/checks.png).

### Approved one-worker demonstration

The following reproduces the sampling sequence with the screenshot
polling omitted. Run only with permission on a development machine.
The default configuration was untouched. No memory or disk stress was used.

```bash
exe=$PWD/resource_monitor
d=$(mktemp -d)
(
  cd "$d" || exit 1
  printf 'cpu_warning=10\nlog_path=events.log\n' > demo.conf
  "$exe" --config demo.conf --samples 23 &
  app=$!
  sleep 2.5
  stress-ng --cpu 1 --timeout 15s >worker 2>&1
  wait "$app"
  cat events.log
)
```

Xvfb hosted an isolated 82×24 XTerm. xwd captured only that window
and the images were converted to PNG. [Update 2](../docs/screenshots/dashboard.png)
showed 0.50%. At [update 8](../docs/screenshots/warning.png) the fifth high
sample triggered a warning at 02:32:38. The worker led with 101.87% on
a one-core scale. The worker finished in 15.02 s. [Update 19](../docs/screenshots/recovery.png)
recorded recovery at 02:32:49. The [event record](../docs/screenshots/events.png)
had exactly two lines. The 10% warning was temporary. The default is 80%.

### Reproducibility and delivery

Windows Git cloned private main into a new temporary directory using
`git clone --quiet --branch main --single-branch https://github.com/jonzib001/OS_System_Resource_Monitor.git`
with a fresh destination argument. HEAD was cb530ce043e9297630d6337ece6ca712b2d21799.
In Ubuntu WSL inside that checkout the following completed successfully.

```bash
make -s && make -s test
./resource_monitor --samples 3 --plain | grep "Sample "
make -s clean && make -s
git status --short --branch
```

All three frame numbers appeared. The checkout remained clean on main.
Repeated the clone procedure after publication at a8e7bdf. The PDF and all
eight screenshots matched their local SHA-256 hashes. In WSL, bash -n
tests/verify_linux.sh passed, all eight C suites passed, the monitor printed
three samples and a clean rebuild succeeded. The clone remained clean.
Instructor access and submission still require confirmation.
