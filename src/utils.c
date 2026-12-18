#include "utils.h"
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <unistd.h>

bool read_text(const char *path, char *buffer, size_t capacity)
{
    if (capacity == 0) {
        errno = EINVAL;
        return false;
    }
    buffer[0] = '\0';
    int fd;
    do {
        fd = open(path, O_RDONLY);
    } while (fd < 0 && errno == EINTR);
    if (fd < 0)
        return false;

    int error = 0;
    size_t used = 0;
    for (;;) {
        /* One extra byte distinguishes an exact fit from truncated input. */
        size_t room = capacity - 1 - used;
        char extra;
        ssize_t n = room ? read(fd, buffer + used, room) : read(fd, &extra, 1);
        if (n == 0)
            break;
        if (n < 0) {
            if (errno == EINTR)
                continue;
            error = errno;
            break;
        }
        if (!room) {
            error = EOVERFLOW;
            break;
        }
        used += (size_t)n;
    }
    buffer[used] = '\0';
    if (close(fd) < 0 && !error)
        return false;
    if (error)
        errno = error;
    return error == 0;
}

bool parse_uint(const char **cursor, uint64_t *value)
{
    const char *p = *cursor;
    while (*p == ' ' || *p == '\t')
        ++p;
    if (!isdigit((unsigned char)*p))
        return false;

    char *end;
    errno = 0;
    uintmax_t number = strtoumax(p, &end, 10);
    if (errno == ERANGE || number > UINT64_MAX)
        return false;
    *value = number;
    *cursor = end;
    return true;
}
