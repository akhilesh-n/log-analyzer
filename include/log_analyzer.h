#ifndef LOG_ANALYZER_H
#define LOG_ANALYZER_H

#include <stddef.h>

#define LOG_LINE_MAX 1024

typedef enum {
    LOG_INFO = 0,
    LOG_WARN,
    LOG_ERROR,
    LOG_LEVEL_COUNT
} LogLevel;

typedef struct {
    size_t info;
    size_t warn;
    size_t error;
    size_t malformed;
} LogCounts;

#ifdef __cplusplus
extern "C" {
#endif

/* Returns 0 on success, or a nonzero value if the file cannot be opened. */
int log_analyzer_count_file(const char *path, LogCounts *counts);

#ifdef __cplusplus
}
#endif

#endif
