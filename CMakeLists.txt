cmake_minimum_required(VERSION 3.21)
project(LogAnalyzer LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

add_library(log_analyzer src/log_analyzer.c)
target_include_directories(log_analyzer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(log-analyzer src/main.c)
target_link_libraries(log-analyzer PRIVATE log_analyzer)

enable_testing()
find_package(GTest REQUIRED)

add_executable(test_log_analyzer_unit tests/unit/test_log_analyzer.cpp)
target_link_libraries(test_log_analyzer_unit PRIVATE log_analyzer GTest::gtest_main)
set_target_properties(test_log_analyzer_unit PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)
include(GoogleTest)
gtest_discover_tests(test_log_analyzer_unit
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    PROPERTIES LABELS unit
)

add_executable(test_log_analyzer_functional tests/functional/test_log_analyzer.c)
set_target_properties(test_log_analyzer_functional PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
)

add_test(
    NAME functional_cli
    COMMAND test_log_analyzer_functional
        $<TARGET_FILE:log-analyzer>
        "${CMAKE_CURRENT_BINARY_DIR}/tests/functional/fixtures/sample.log"
)
set_tests_properties(functional_cli PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    LABELS "functional"
)

add_custom_target(collect-results
    COMMAND "${CMAKE_COMMAND}"
        "-DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}"
        "-DBINARY_DIR=${CMAKE_CURRENT_BINARY_DIR}"
        "-DCMAKE_COMMAND=${CMAKE_COMMAND}"
        "-DCTEST_COMMAND=${CMAKE_CTEST_COMMAND}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CollectResults.cmake"
    DEPENDS log-analyzer test_log_analyzer_unit test_log_analyzer_functional
    USES_TERMINAL
)

add_custom_target(run-app
    COMMAND "${CMAKE_COMMAND}" -E chdir "${CMAKE_CURRENT_BINARY_DIR}"
        "${CMAKE_CURRENT_BINARY_DIR}/log-analyzer"
        "${CMAKE_CURRENT_BINARY_DIR}/tests/functional/fixtures/sample.log"
    DEPENDS log-analyzer
    USES_TERMINAL
)

add_custom_target(run-unit
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/test-reports"
    COMMAND "${CMAKE_COMMAND}" -E chdir "${CMAKE_CURRENT_BINARY_DIR}"
        "${CMAKE_CURRENT_BINARY_DIR}/test_log_analyzer_unit"
        "--gtest_output=xml:${CMAKE_CURRENT_BINARY_DIR}/test-reports/unit-results.xml"
    DEPENDS test_log_analyzer_unit
    USES_TERMINAL
)

add_custom_target(run-functional
    COMMAND "${CMAKE_COMMAND}" -E chdir "${CMAKE_CURRENT_BINARY_DIR}"
        "${CMAKE_CURRENT_BINARY_DIR}/test_log_analyzer_functional"
        "${CMAKE_CURRENT_BINARY_DIR}/log-analyzer"
        "${CMAKE_CURRENT_BINARY_DIR}/tests/functional/fixtures/sample.log"
    DEPENDS log-analyzer test_log_analyzer_functional
    USES_TERMINAL
)

add_custom_target(run-tests
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/test-reports"
    COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${CMAKE_CURRENT_BINARY_DIR}"
        --output-on-failure
        --output-junit "${CMAKE_CURRENT_BINARY_DIR}/test-reports/ctest-results.xml"
    DEPENDS run-unit run-functional
    USES_TERMINAL
)

add_custom_target(verify-all
    DEPENDS run-tests
)

add_custom_target(clean-all
    COMMAND "${CMAKE_COMMAND}" -E chdir "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_COMMAND}" -E remove_directory "${CMAKE_CURRENT_BINARY_DIR}"
    USES_TERMINAL
)

file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/tests/unit/fixtures"
     DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/tests/unit")
file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/tests/functional/fixtures"
     DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/tests/functional")
