#ifndef UTILS_H
#define UTILS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Capacity includes the trailing NUL. Failure returns false and sets errno. */
bool read_text(const char *path, char *buffer, size_t capacity);
bool parse_uint(const char **cursor, uint64_t *value);
#endif
