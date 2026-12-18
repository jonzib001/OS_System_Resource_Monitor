#ifndef ALERTS_H
#define ALERTS_H

#include "config.h"
#include "process.h"

typedef enum { NORMAL, WARNING, CRITICAL } Severity;
typedef struct {
    Severity level;
    unsigned warning_run, critical_run;
    bool verified;
} AlertState;

typedef struct {
    bool valid;
    double percent;
    const Process *leader;  /* Borrowed until the current snapshot is released. */
    uint64_t used, other;   /* Disk: used/available bytes. Swap: used/total KiB. */
} Reading;

extern const char *const resource_name[RESOURCE_COUNT];
extern const char *const level_name[3];

/* Returns true only on a transition. No I/O or clock access. */
bool update_alert(AlertState *state, Reading sample, Limits limits, unsigned persistence);
bool log_event(const Config *cfg, Resource resource, Severity from, Severity to,
               Reading sample);
#endif
