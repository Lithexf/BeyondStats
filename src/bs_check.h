#ifndef BS_CHECK_H
#define BS_CHECK_H

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <sqlite3.h>

/* Only SQLITE_ROW and SQLITE_DONE are successful step results. */
static inline int bs_step_ok(int rc)
{
    return rc == SQLITE_ROW || rc == SQLITE_DONE;
}

#define BS_STEP_OK(stmt) bs_step_ok(sqlite3_step(stmt))

/* Returns 1 when the complete result fit, 0 on truncation or encoding error. */
static inline int bs_snprintf(char *out, size_t size, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int n = vsnprintf(out, size, format, args);
    va_end(args);
    return n >= 0 && (size_t)n < size;
}

#endif
