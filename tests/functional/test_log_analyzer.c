#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int run_cli(const char *analyzer, const char *input, char *output,
                   size_t output_size, char *error, size_t error_size) {
    int stdout_pipe[2];
    int stderr_pipe[2];

    if (pipe(stdout_pipe) != 0 || pipe(stderr_pipe) != 0) {
        return -1;
    }

    pid_t pid = fork();
    if (pid < 0) return -1;

    if (pid == 0) {
        close(stdout_pipe[0]);
        close(stderr_pipe[0]);
        dup2(stdout_pipe[1], STDOUT_FILENO);
        dup2(stderr_pipe[1], STDERR_FILENO);
        close(stdout_pipe[1]);
        close(stderr_pipe[1]);

        if (input) execl(analyzer, analyzer, input, (char *)NULL);
        else execl(analyzer, analyzer, (char *)NULL);
        _exit(127);
    }

    close(stdout_pipe[1]);
    close(stderr_pipe[1]);

    FILE *stdout_file = fdopen(stdout_pipe[0], "r");
    FILE *stderr_file = fdopen(stderr_pipe[0], "r");
    if (!stdout_file || !stderr_file) {
        if (stdout_file) fclose(stdout_file);
        if (stderr_file) fclose(stderr_file);
        return -1;
    }

    size_t out_len = fread(output, 1, output_size - 1, stdout_file);
    size_t err_len = fread(error, 1, error_size - 1, stderr_file);
    output[out_len] = '\0';
    error[err_len] = '\0';

    fclose(stdout_file);
    fclose(stderr_file);

    int status;
    waitpid(pid, &status, 0);
    if (!WIFEXITED(status)) return -1;
    return WEXITSTATUS(status);
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <log-analyzer> <sample-log>\n", argv[0]);
        return 1;
    }

    char output[4096];
    char error[4096];
    int result = run_cli(argv[1], argv[2], output, sizeof(output), error, sizeof(error));

    if (result != 0) {
        fprintf(stderr, "Functional failure: sample log exited with %d\n%s", result, error);
        return 1;
    }

    const char *expected[] = {"INFO:  3", "WARN:  2", "ERROR: 2", "Malformed: 2"};
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        if (!strstr(output, expected[i])) {
            fprintf(stderr, "Functional failure: missing output '%s'\n%s", expected[i], output);
            return 1;
        }
    }

    result = run_cli(argv[1], "tests/functional/fixtures/does-not-exist.log",
                     output, sizeof(output), error, sizeof(error));
    if (result == 0) {
        fprintf(stderr, "Functional failure: missing file unexpectedly succeeded\n");
        return 1;
    }
    if (!strstr(error, "cannot open log file")) {
        fprintf(stderr, "Functional failure: missing-file error was not reported\n%s", error);
        return 1;
    }

    puts("All functional CLI tests passed");
    return 0;
}
