# Log Analyzer

A Linux command-line application written in C that reads a log file and counts `INFO`, `WARN`, and `ERROR` entries. It is designed as a small application around which CMake, CTest, GoogleTest, CI, and DevOps practices can be learned.

## Input format

Each input line must use:

```text
YYYY-MM-DD LEVEL message
```

Supported levels are:

- `INFO`
- `WARN`
- `ERROR`

The application validates the date, required fields, supported level, and a maximum line length of 1024 characters. Invalid lines are counted as malformed and reported on standard error.

Example:

```text
2026-11-24 INFO Application started
2026-11-24 WARN Disk space is low
2026-11-24 DEBUG Unsupported log level
This is not a valid log entry
```

Example summary:

```text
INFO:  3
WARN:  2
ERROR: 2
Malformed: 2
```

Exit behavior:

- `0`: processing completed successfully
- `64`: invalid command-line arguments
- `65`: invalid API arguments
- `66`: unreadable or missing input file
- `74`: error while reading the file

An empty file produces zero counts.

## Project structure

```text
log-analyzer/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── include/
│   └── log_analyzer.h
├── src/
│   ├── log_analyzer.c
│   └── main.c
├── tests/
│   ├── unit/
│   │   ├── test_log_analyzer.cpp
│   │   └── fixtures/
│   │       ├── sample.log
│   │       └── empty.log
│   └── functional/
│       ├── test_log_analyzer.c
│       └── fixtures/
│           └── sample.log
└── build/                 # Generated build directory
```

- `include/` contains the public C library interface.
- `src/log_analyzer.c` contains parsing and counting logic.
- `src/main.c` contains command-line argument handling and output.
- `tests/unit/` contains GoogleTest tests for library behavior.
- `tests/functional/` contains C tests that execute the real CLI and verify behavior.
- `build/` is generated and should not be committed.

## Prerequisites

Ubuntu or Debian with WSL is used in this project:

```sh
sudo apt update
sudo apt install -y build-essential cmake libgtest-dev
```

This installs:

- GCC and Make through `build-essential`
- CMake
- GoogleTest and GoogleMock through `libgtest-dev`

Verify the tools:

```sh
cc --version
c++ --version
cmake --version
ctest --version
make --version
dpkg-query -W -f='GoogleTest package: ${Version}\n' libgtest-dev
```

## Installed toolchain versions

| Tool | Version | Package/source |
|---|---|---|
| GCC C compiler | 15.2.0 | `cc (Ubuntu 15.2.0-16ubuntu1) 15.2.0` |
| GCC C++ compiler | 15.2.0 | `c++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0` |
| CMake | 4.2.3 | Ubuntu package |
| CTest | 4.2.3 | Bundled with CMake |
| GNU Make | 4.4.1 | Ubuntu package |
| GoogleTest | 1.17.0 | `libgtest-dev` package version `1.17.0-1build1` |

CMake uses C11 for C sources and C++17 for the GoogleTest executable.

## Configure and build

From the `log-analyzer` directory:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
```

Build specific targets:

```sh
# Application and library only
cmake --build build --target log-analyzer

# GoogleTest unit-test executable only
cmake --build build --target test_log_analyzer_unit

# C functional-test executable only
cmake --build build --target test_log_analyzer_functional
```

CMake builds targets in the `build/` directory. The project uses C11 and enables C++17 only for GoogleTest code.

## Independent application and test runs

Run only the application:

```sh
cmake --build build --target run-app --parallel
```

Run only GoogleTest unit tests:

```sh
cmake --build build --target run-unit --parallel
```

Run only the C functional test:

```sh
cmake --build build --target run-functional --parallel
```

Run CTest directly:

```sh
cmake --build build --target run-tests --parallel
```

Run Build + Unit Test + Functional Test together:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target verify-all --parallel
```

Clean rebuild plus complete verification:

```sh
rm -rf build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target verify-all --parallel
```

## Run the application

```sh
./build/log-analyzer tests/functional/fixtures/sample.log
```

Run with no arguments or a missing file to verify errors:

```sh
./build/log-analyzer
./build/log-analyzer tests/functional/fixtures/does-not-exist.log
```

## Run tests

Run all tests:

```sh
ctest --test-dir build --output-on-failure
```

Run only GoogleTest unit tests:

```sh
ctest --test-dir build --output-on-failure -L unit
```

Run only the C functional test:

```sh
ctest --test-dir build --output-on-failure -L functional
```

Run GoogleTest directly:

```sh
./build/test_log_analyzer_unit
./build/test_log_analyzer_unit --gtest_filter=LogAnalyzer.CountsSampleLog
```

Run the functional executable directly:

```sh
./build/test_log_analyzer_functional ./build/log-analyzer \
  tests/functional/fixtures/sample.log
```

## JUnit and CTest XML

Generate CTest JUnit XML with CMake/CTest 3.21 or newer:

```sh
ctest --test-dir build --output-on-failure \
  --output-junit build/test-reports/ctest-results.xml
```

## GitHub Actions CI

The workflow at `.github/workflows/build.yml` runs for pull requests targeting `main`, new commits pushed to those pull requests, and pushes to `main`. It has three dependent jobs: **Build** compiles the application and both test executables, **Unit Tests** downloads and runs the compiled unit-test executable, and **Functional Tests** downloads and runs the same build outputs after unit tests pass. Each job reports a separate check; a failed job prevents dependent jobs from running.

All jobs target the self-hosted Linux x64 runner with the custom `wsl` label. Install the compiler, CMake, and GoogleTest dependencies on that runner before starting it; the workflow does not use `sudo` or install packages.

The Build job packages the application executable, both test executables, and their fixtures into `ci-build-output.tar.gz`; it also uploads the CMake configure and build logs. Unit Tests downloads this archive and uploads its test log and JUnit XML report. Functional Tests downloads the same archive and uploads its test log. Both test jobs download from the same workflow run, and the download logs verify matching artifact digests, so tests run the binaries built for that commit rather than rebuilding another revision. A failed Build skips Unit Tests, and a failed Unit Tests job skips Functional Tests. Each job's outputs are GitHub Actions artifacts retained for 14 days and available from the workflow run's **Summary** page.

The `main` ruleset requires **Build**, **Unit Tests**, and **Functional Tests**. At the latest check on 2026-11-28, its required approval count was 0; set this to 1 if a human approval must gate merges. Auto-merge queues a PR until all configured rules pass; it does not remove the manual merge option. Repository administrators can change rules or configure bypass access, but the active ruleset had no bypass actors, so a merge with green checks and a zero-approval requirement does not demonstrate that a rule was bypassed. PR #5 was merged by the repository owner after all three checks passed; no approval was recorded.

The repository is public and all pull-request code currently runs on the personal WSL runner. Only accept PRs from trusted sources until the runner policy is changed; untrusted PR code can access the runner's local environment.

## Clean build

Standard CMake clean removes compiled outputs but keeps `build/`, CMake configuration, reports, logs, and copied fixtures:

```sh
cmake --build build --target clean
```

For a complete clean rebuild, remove `build/` externally and reconfigure:

```sh
cd /home/akstu/DevOpsProject/log-analyzer
rm -rf build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target verify-all --parallel
```

Do not use a CMake target to remove the build directory itself; the build process and shell can retain a deleted working directory.

## GoogleTest integration

GoogleTest is a C++ unit-test framework. The project therefore enables C and CXX in CMake.

CMake registers each GoogleTest test using:

```cmake
include(GoogleTest)
gtest_discover_tests(test_log_analyzer_unit
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    PROPERTIES LABELS unit
)
```

The C library is linked to the C++ test executable. The public C header declares C linkage under `extern "C"` so C symbols are not C++-mangled.

## Functional test design

The C functional test executes the real `log-analyzer` process rather than calling the C library directly. It verifies:

- Expected counts from the sample log
- A nonzero exit status for a missing file
- A clear missing-file error

CTest registration labels this test `functional`.

## Organized build logs and test reports

Run the CMake reporting target after configuring CMake:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target collect-results --parallel
```

The target creates:

```text
build/
├── logs/
│   ├── log-analyzer-build.log
│   ├── log-analyzer-build.status
│   ├── test_log_analyzer_unit-build.log
│   ├── test_log_analyzer_unit-build.status
│   ├── test_log_analyzer_functional-build.log
│   └── test_log_analyzer_functional-build.status
└── test-reports/
    ├── ctest.log
    ├── ctest-results.xml
    ├── unit.log
    ├── unit-results.xml
    ├── functional.log
    └── test-status.txt
```

- `*.build.log` contains build output for that target.
- `*.build.status` contains `PASS` or `FAIL`.
- `ctest.log` contains all CTest output.
- `ctest-results.xml` is the combined CTest JUnit-compatible report.
- `unit.log` contains direct GoogleTest console output.
- `unit-results.xml` contains individual GoogleTest testcase results.
- `functional.log` contains direct C functional-test output.
- `test-status.txt` contains build status, individual CTest tests, individual GoogleTest tests, functional status, and final overall status.
