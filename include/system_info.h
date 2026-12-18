#ifndef SYSTEM_INFO_H
#define SYSTEM_INFO_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool read_uptime(uint64_t *seconds);
bool format_uptime(uint64_t seconds, char *buffer, size_t capacity);
#endif
