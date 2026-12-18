# Monitor architecture

The application runs as a single Linux user process. Each arrow describes
a call or data dependency. The interface names are those used in C. A libc
wrapper may invoke a differently named kernel operation.

```mermaid
flowchart TB
    subgraph User["User space"]
        Options["CLI and thresholds.conf"] --> Config["config.c / load_config"]
        Config --> Main["main.c / main"]
        Main --> Wait["install_handlers and wait_interval"]
        Main --> Rates["cpu.c / read_cpu, cpu_usage<br/>process.c / scan_processes, measure_processes"]
        Main --> Mem["memory.c / read_memory"]
        Rates --> IO["utils.c / read_text"]
        Mem --> IO
        Main --> Collect["collect_sample"]
        Collect --> Rank["process.c / top_processes"]
        Collect --> Info["disk.c / read_disk<br/>system_info.c / read_uptime"]
        Main --> Eval["evaluate_alerts"]
        Eval --> State["alerts.c / update_alert"]
        Eval -->|transition| Logger["alerts.c / log_event"]
        Collect --> View["Dashboard data"]
        Eval --> View
        View --> Render["dashboard.c / render_dashboard"]
        Render --> Output["Terminal or redirected stdout"]
    end
    subgraph Kernel["Linux kernel services"]
        Signals["Signals and timed waits"]
        Proc["procfs / CPU, memory and PID accounting"]
        System["Filesystem statistics and uptime"]
        Log["Filesystem / event log"]
    end
    Wait <-->|sigaction, sigprocmask, pselect| Signals
    Rates <-->|directory operations| Proc
    IO <-->|open, read, close| Proc
    Info <-->|statvfs, sysinfo| System
    Logger -->|open, fstat, write, close| Log
```

The current snapshot owns the process records. The dashboard borrows pointers
to the displayed rows and to each CPU or memory leader until rendering finishes.
Changing the displayed sort does not change which leader an event records.
The renderer reads the completed sample without scanning the machine again.
Process timing uses CLOCK_MONOTONIC. Event timestamps use local wall time.
