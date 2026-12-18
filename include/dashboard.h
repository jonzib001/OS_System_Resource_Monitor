#ifndef DASHBOARD_H
#define DASHBOARD_H

#include "alerts.h"
#include "memory.h"
#include "disk.h"

typedef struct {
    bool live, color;
} Display;

/* All process pointers are borrowed for the duration of this update. */
typedef struct {
    uint64_t number;
    char uptime[40];
    Memory memory;
    Disk disk;
    bool scan_valid;
    size_t visible, count;
    const Process *rows[MAX_TOP];
    Reading readings[RESOURCE_COUNT];
    Severity before[RESOURCE_COUNT];
    AlertState alerts[RESOURCE_COUNT];
    int log_error;
    unsigned long logged;
} Dashboard;

Display display_mode(const Config *cfg);
bool render_dashboard(Display mode, const Config *cfg, const Dashboard *view);
#endif
