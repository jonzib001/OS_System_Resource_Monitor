# Sampling and shutdown

```mermaid
flowchart TD
    Start([Start]) --> Load["load_config"]
    Load -->|help or invalid input| Return["Print help or error and exit"]
    Load -->|valid| Setup["install_handlers and display_mode"]
    Setup -->|failure| Return
    Setup --> Initial["Show warm-up on live terminal<br/>scan_processes and read_cpu for baseline"]
    Initial --> Check{"Stop requested or sample limit reached?"}
    Check -->|yes| Clean["free_snapshot and return status"]
    Check -->|no| Wait["wait_interval via pselect"]
    Wait -->|stop signal or error| Clean
    Wait -->|timeout| Read["read_cpu, scan_processes and read_memory"]
    Read --> Match["measure_processes, release prior array<br/>and retain current snapshot"]
    Match --> Collect["cpu_usage and collect_sample<br/>rank rows, read disk and uptime"]
    Collect --> Eval["evaluate_alerts calls update_alert for each resource"]
    Eval --> Change{"Severity changed?"}
    Change -->|yes| Log["log_event or retain log error"]
    Change -->|no| Next{"More resources?"}
    Log --> Next
    Next -->|yes| Eval
    Next -->|no| Draw["render_dashboard and flush stdout"]
    Draw -->|success| Check
    Draw -->|output failure| Clean
    Clean --> End([Exit])
    Signal["SIGINT or SIGTERM"] --> Flag["request_stop sets stopping"]
    Flag -.-> Check
```

Only completed intervals count as samples. Missing values display as N/A.
A missing reading cannot confirm a transition. A logging failure leaves
the related alert visible. No signal handler performs I/O or frees memory.
The terminal stays in its original input mode with the cursor visible.
