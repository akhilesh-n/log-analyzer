#include "log_analyzer.h"

#include <stdio.h>

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <log-file>\n", argv[0]);
        return 64;
    }

    LogCounts counts;
    int result = log_analyzer_count_file(argv[1], &counts);
    if (result == 1) {
        fprintf(stderr, "Error: cannot open log file: %s\n", argv[1]);
        return 66;
    }
    if (result == 2) {
        fprintf(stderr, "Error: invalid arguments passed to analyzer\n");
        return 65;
    }
    if (result == 3) {
        fprintf(stderr, "Error: failed while reading log file: %s\n", argv[1]);
        return 74;
    }

    printf("INFO:  %zu\n", counts.info);
    printf("WARN:  %zu\n", counts.warn);
    printf("ERROR: %zu\n", counts.error);
    printf("Malformed: %zu\n", counts.malformed);
    return 0;
}
