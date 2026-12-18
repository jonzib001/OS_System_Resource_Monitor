# CS311 viva guide

Start with one complete walk-through. Open [main.c](../src/main.c), then
use [the flowchart](flowchart.png). Have each member explain a calculation,
an error path and one test without relying on the same memorized example.

## Architecture and kernel interfaces

| Question | Short answer and code location |
|---|---|
| Why this project? | It shows how processes compete for CPU and memory and how repeated observations separate a short spike from sustained pressure. |
| Why C? | We can see descriptors, structures, memory ownership, numeric parsing and error returns. Python only drives the optional terminal tests. |
| What is a system call? | A controlled request from user code to a kernel service. In utils.c, read_text opens a file, reads bytes and closes the descriptor. |
| Did you implement a new system call? | No. The application calls existing Linux interfaces from user space. There is no kernel patch. |
| Does every syscall switch processes? | No. Execution can enter kernel mode and return to the same task without a scheduler context switch. |
| What is procfs? | A virtual filesystem exposing kernel-maintained data. The kernel supplies the contents on read. It does not expose raw PCB memory. |
| What is a file descriptor? | A per-process integer handle. A nonnegative open result is valid, including zero. A negative result signals an error. |
| What does read return? | Positive byte count, zero at EOF or -1 on failure. Short reads are possible. read_text retries EINTR, detects truncation, adds a final NUL and closes the file. |
| Why can open appear as openat? | libc can implement one source API with a different kernel entry point. readdir also appeared as getdents64 and statvfs as statfs here. |
| What did strace prove? | The executable queried procfs and filesystem statistics, slept with pselect6 and wrote event bytes through a descriptor. A vDSO clock query need not appear. |
| Why separate modules and headers? | Headers specify interfaces. Parsing, calculation, alerts and drawing can be tested independently. See [architecture](architecture.png). |

## Resource calculations

| Question | Answer |
|---|---|
| Why two snapshots? | /proc/stat is cumulative. cpu_usage subtracts successive counters to measure the interval. A first reading cannot provide a recent rate. |
| What counts as idle? | idle plus iowait. Steal remains in the busy side. Linux iowait can decrease, so any regressing counter invalidates the interval. |
| Why exclude guest fields? | Guest time is already included in user and nice. Adding guest again counts the same time twice. |
| What is scheduling? | The kernel chooses runnable tasks. The monitor reads accounting results and never changes scheduling decisions. |
| Why MemAvailable? | It estimates usable capacity including reclaimable cache. MemFree is only completely unused RAM. See parse_memory in memory.c. |
| What if fields are missing? | The affected metric becomes N/A. Missing MemAvailable does not force swap data to be discarded. |
| What is virtual memory? | A process uses a virtual address space mapped to physical pages and other backing. Swap is one possible location for evicted pages. |
| How is disabled swap different from 0%? | A zero total means disabled, so there is no valid percentage. Our WSL run had 2,048 MiB enabled with zero used. |
| How is disk utilization calculated? | disk_capacity uses block counts and fragment size. Usage is used divided by used plus space available to ordinary users. Reserved blocks explain differences from used divided by total. |
| Why can df display 2% for 1.02%? | df rounds its percentage up to a whole number. Compare the byte counts using df -B1 /. |
| Does this measure disk speed? | No. It measures occupied filesystem capacity. In WSL, / describes the Ubuntu volume. |
| How is uptime obtained? | read_uptime calls sysinfo. format_uptime splits seconds into days, hours, minutes and seconds. |

### Work these out by hand

1. **System CPU.** A total change of 100 and idle change of 20 gives 100 × (100 − 20) / 100 = 80%. Zero change gives N/A. Reproduce with [test_cpu.c](../tests/test_cpu.c).
2. **Process CPU.** A task gains 75 user and 25 system ticks over 0.5 s at 100 ticks/s. It used 100 / 50 = 2 CPU equivalents, or 200%. This is synthetic. The system-wide percentage stays within 0–100%.
3. **RSS.** Twelve pages at 4,096 bytes equal 48 KiB. Against a synthetic 192 KiB total that is 25%. See [test_process.c](../tests/test_process.c).
4. **Disk.** With 100 blocks, 40 free and 15 available, used is 60. The user-capacity fraction is 60 / 75 = 80%.

## Process management

| Question | Answer |
|---|---|
| What is a PID? | A process identifier that Linux may reuse. measure_processes requires the same PID and field 22 start time before subtracting ticks. |
| How do you count processes? | scan_processes selects positive numeric /proc entries. Visible PIDs count successfully parsed current records. Restricted or vanished entries can be missed. |
| Which fields matter? | In /proc/PID/stat, 1 is PID, 2 name, 3 state, 14 and 15 CPU ticks, 22 start time, 24 RSS pages. |
| Why find the last parenthesis? | A name may contain spaces or a closing parenthesis. Splitting the whole record on spaces would shift field positions. |
| What do states mean? | R running or runnable, S interruptible sleep, D uninterruptible sleep, T stopped, t tracing stop, Z zombie. Other codes remain visible. |
| What is a zombie? | The child has exited. Its parent has yet to collect termination status. test_exit uses waitpid to reap its own child. |
| What if a process disappears? | An unreadable record is skipped. Only current rows are displayed. New and reused PIDs have CPU N/A until there is a matching baseline. |
| What is RSS? | Estimated physical residency. Shared pages can appear in multiple processes, so adding all RSS values can double-count memory. |
| Why does ps differ? | ps generally shows lifetime CPU. The monitor uses a recent interval. RSS from stat can also differ from status, and the samples occur at different times. |
| How do you find leaders? | qsort orders by PID, bsearch finds the earlier row and top_processes inserts pointers into a bounded ranked list. Valid values precede missing ones. Ties favor the smaller PID. |
| Who owns process memory? | ProcessSnapshot owns its grown array. Dashboard rows borrow pointers. main releases the old array after matching and the last array before exit. |

## Alert logic and configuration

| Question | Answer |
|---|---|
| What makes the feature distinctive? | Independent persistence counters, severity transitions, process context and recovery history. It is a deterministic state machine. |
| What happens at 80%? | The default CPU warning counter increments on equality. Four highs then a low produce no warning. The fifth uninterrupted high confirms WARNING. |
| Is five samples exactly five seconds? | No. The configured wait and collection overhead affect elapsed time. Five observations are counted. |
| Why two counters? | A critical sample also qualifies as a warning. A confirmed critical streak takes precedence, so direct critical entry is possible. |
| How does recovery work? | CRITICAL falls to WARNING immediately in the warning band. Either active level returns to NORMAL below warning. |
| What if a reading is unavailable? | Pending counters reset. An active severity remains unverified. There is no false recovery. |
| Why no duplicate records? | evaluate_alerts only calls log_event when update_alert reports a changed severity. A later new episode can create a new record. |
| Can the leader prove causation? | No. It is a possible contributor at the current instant. Disk and swap use system-wide context without assigning blame to a PID. |
| What does O_APPEND do? | Each write starts at the current end of the file. append_record retries interruptions and advances past bytes already written. |
| What if logging fails? | stderr and the dashboard show the error. Monitoring and state transitions continue. The failed event is not retried. |
| Which settings win? | Compiled defaults, then the chosen configuration file, then CLI interval. Unknown and duplicate keys fail. An explicit file is mandatory. |

## Timing, shutdown and testing

| Question | Answer |
|---|---|
| Why pselect? | wait_interval sleeps with no descriptors and atomically restores the original signal mask for the wait. This closes the gap between checking the flag and sleeping. |
| Why use CLOCK_MONOTONIC? | It measures elapsed time independently of wall-clock corrections. Event timestamps need local wall time instead. |
| How does Ctrl+C work? | The terminal generates SIGINT. request_stop sets a volatile sig_atomic_t flag. Main notices it and frees memory. SIGTERM follows the same path. |
| Why avoid printf or free in the handler? | They can interrupt unsafe internal state. Keep the handler minimal and perform ordinary operations in main. |
| What bug did testing reveal? | A signal interrupted a terminal write. SA_RESTART and buffering a frame fixed the observed failure. The final PTY tests also stopped a 60-second wait promptly. |
| How do you verify no busy loop? | The trace showed pselect6 timing out. A three-frame run consumed 0.0112 CPU seconds over 3.02 s. A short observation is not a universal benchmark. |
| How is output redirected safely? | display_mode checks isatty and TERM. Pipes and --plain receive no escape sequences. --no-color retains live refresh. |
| Why never terminate a high consumer? | A high rate can be legitimate work. The application observes and alerts. Process control is outside its scope. |
| What would you improve? | Longer stability tests, optional per-core views and more flexible display sizing. Explain these as future ideas. |

### Defend the live evidence

Open [the warning](screenshots/warning.png) and [the recovery](screenshots/recovery.png).
Explain why one active worker on four CPUs approached 25% system-wide while
the worker itself read close to 100%. The temporary warning level was 10%.
The saved count rose from one to two. The worker was allowed to finish.
Use [the test record](../tests/test_results.md) to distinguish the live
experiment from synthetic critical and disabled-swap tests.
