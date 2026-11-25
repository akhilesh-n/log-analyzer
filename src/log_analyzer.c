#include "log_analyzer.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>

static int valid_date(const char *date) {
    if (strlen(date) != 10 || date[4] != '-' || date[7] != '-') {
        return 0;
    }
    for (size_t i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue;
        if (!isdigit((unsigned char)date[i])) return 0;
    }

    int year = (date[0]-'0')*1000 + (date[1]-'0')*100 + (date[2]-'0')*10 + date[3]-'0';
    int month = (date[5]-'0')*10 + date[6]-'0';
    int day = (date[8]-'0')*10 + date[9]-'0';

    if (year < 0 || month < 1 || month > 12 || day < 1) return 0;
    const int days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int limit = days[month-1];
    if (month == 2) {
        int leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
        if (leap) limit = 29;
    }
    return day <= limit;
}

static int parse_line(const char *line, LogLevel *level) {
    char date[11] = {0};
    char level_text[6] = {0};

    if (sscanf(line, "%10s %5s", date, level_text) != 2) return 0;
    if (!valid_date(date)) return 0;

    if (strcmp(level_text, "INFO") == 0) *level = LOG_INFO;
    else if (strcmp(level_text, "WARN") == 0) *level = LOG_WARN;
    else if (strcmp(level_text, "ERROR") == 0) *level = LOG_ERROR;
    else return 0;

    return 1;
}

int log_analyzer_count_file(const char *path, LogCounts *counts) {
    if (!path || !counts) return 2;

    memset(counts, 0, sizeof(*counts));
    FILE *file = fopen(path, "r");
    if (!file) return 1;

    char line[LOG_LINE_MAX + 1];
    size_t line_number = 0;

    while (fgets(line, sizeof(line), file)) {
        ++line_number;
        size_t length = strlen(line);

        if (length == LOG_LINE_MAX && line[length - 1] != '\n') {
            fprintf(stderr, "Malformed line %zu: line exceeds %d characters\n",
                    line_number, LOG_LINE_MAX);
            ++counts->malformed;
            int ch;
            while ((ch = fgetc(file)) != '\n' && ch != EOF) {}
            continue;
        }

        line[strcspn(line, "\r\n")] = '\0';
        LogLevel level;
        if (!parse_line(line, &level)) {
            fprintf(stderr, "Malformed line %zu: %s\n", line_number, line);
            ++counts->malformed;
            continue;
        }

        if (level == LOG_INFO) ++counts->info;
        else if (level == LOG_WARN) ++counts->warn;
        else ++counts->error;
    }

    if (ferror(file)) {
        fclose(file);
        return 3;
    }

    fclose(file);
    return 0;
}
