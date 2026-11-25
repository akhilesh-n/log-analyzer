include(ProcessorCount)

set(LOG_DIR "${BINARY_DIR}/logs")
set(REPORT_DIR "${BINARY_DIR}/test-reports")
set(JUNIT_FILE "${REPORT_DIR}/ctest-results.xml")

file(MAKE_DIRECTORY "${LOG_DIR}" "${REPORT_DIR}")

execute_process(
    COMMAND "${CMAKE_COMMAND}" --build "${BINARY_DIR}" --target log-analyzer --parallel
    OUTPUT_VARIABLE app_build_output
    ERROR_VARIABLE app_build_output_error
    RESULT_VARIABLE app_build_result
)
file(WRITE "${LOG_DIR}/log-analyzer-build.log" "${app_build_output}${app_build_output_error}")

execute_process(
    COMMAND "${CMAKE_COMMAND}" --build "${BINARY_DIR}" --target test_log_analyzer_unit --parallel
    OUTPUT_VARIABLE unit_build_output
    ERROR_VARIABLE unit_build_output_error
    RESULT_VARIABLE unit_build_result
)
file(WRITE "${LOG_DIR}/test_log_analyzer_unit-build.log" "${unit_build_output}${unit_build_output_error}")

execute_process(
    COMMAND "${CMAKE_COMMAND}" --build "${BINARY_DIR}" --target test_log_analyzer_functional --parallel
    OUTPUT_VARIABLE functional_build_output
    ERROR_VARIABLE functional_build_output_error
    RESULT_VARIABLE functional_build_result
)
file(WRITE "${LOG_DIR}/test_log_analyzer_functional-build.log" "${functional_build_output}${functional_build_output_error}")

if(app_build_result EQUAL 0)
    file(WRITE "${LOG_DIR}/log-analyzer-build.status" "PASS\n")
else()
    file(WRITE "${LOG_DIR}/log-analyzer-build.status" "FAIL\n")
endif()

if(unit_build_result EQUAL 0)
    file(WRITE "${LOG_DIR}/test_log_analyzer_unit-build.status" "PASS\n")
else()
    file(WRITE "${LOG_DIR}/test_log_analyzer_unit-build.status" "FAIL\n")
endif()

if(functional_build_result EQUAL 0)
    file(WRITE "${LOG_DIR}/test_log_analyzer_functional-build.status" "PASS\n")
else()
    file(WRITE "${LOG_DIR}/test_log_analyzer_functional-build.status" "FAIL\n")
endif()

execute_process(
    COMMAND "${CTEST_COMMAND}" --test-dir "${BINARY_DIR}" --output-on-failure --output-junit "${JUNIT_FILE}"
    OUTPUT_VARIABLE ctest_output
    ERROR_VARIABLE ctest_output_error
    RESULT_VARIABLE ctest_result
)
file(WRITE "${REPORT_DIR}/ctest.log" "${ctest_output}${ctest_output_error}")

execute_process(
    COMMAND "${BINARY_DIR}/test_log_analyzer_unit" "--gtest_output=xml:${REPORT_DIR}/unit-results.xml"
    WORKING_DIRECTORY "${SOURCE_DIR}"
    OUTPUT_VARIABLE unit_output
    ERROR_VARIABLE unit_output_error
    RESULT_VARIABLE unit_result
)
file(WRITE "${REPORT_DIR}/unit.log" "${unit_output}${unit_output_error}")

execute_process(
    COMMAND "${BINARY_DIR}/test_log_analyzer_functional"
            "${BINARY_DIR}/log-analyzer"
            "${SOURCE_DIR}/tests/functional/fixtures/sample.log"
    WORKING_DIRECTORY "${SOURCE_DIR}"
    OUTPUT_VARIABLE functional_output
    ERROR_VARIABLE functional_output_error
    RESULT_VARIABLE functional_result
)
file(WRITE "${REPORT_DIR}/functional.log" "${functional_output}${functional_output_error}")

set(app_build_status FAIL)
if(app_build_result EQUAL 0)
    set(app_build_status PASS)
endif()
set(unit_build_status FAIL)
if(unit_build_result EQUAL 0)
    set(unit_build_status PASS)
endif()
set(functional_build_status FAIL)
if(functional_build_result EQUAL 0)
    set(functional_build_status PASS)
endif()

set(ctest_status FAIL)
if(ctest_result EQUAL 0)
    set(ctest_status PASS)
endif()
set(unit_status FAIL)
if(unit_result EQUAL 0)
    set(unit_status PASS)
endif()
set(functional_status FAIL)
if(functional_result EQUAL 0)
    set(functional_status PASS)
endif()

set(OVERALL_STATUS PASS)
if(NOT app_build_status STREQUAL PASS)
    set(OVERALL_STATUS FAIL)
endif()
if(NOT unit_build_status STREQUAL PASS)
    set(OVERALL_STATUS FAIL)
endif()
if(NOT functional_build_status STREQUAL PASS)
    set(OVERALL_STATUS FAIL)
endif()
if(NOT ctest_status STREQUAL PASS)
    set(OVERALL_STATUS FAIL)
endif()
if(NOT unit_status STREQUAL PASS)
    set(OVERALL_STATUS FAIL)
endif()
if(NOT functional_status STREQUAL PASS)
    set(OVERALL_STATUS FAIL)
endif()

set(summary "Overall: ${OVERALL_STATUS}\n")
set(summary "${summary}\nBuild status:\n")
set(summary "${summary}Application build: ${app_build_status}\n")
set(summary "${summary}Unit build: ${unit_build_status}\n")
set(summary "${summary}Functional build: ${functional_build_status}\n")
set(summary "${summary}\nCTest test status:\n")

string(REGEX MATCHALL "Test #[0-9]+: [^\n]+" ctest_lines "${ctest_output}")
foreach(line IN LISTS ctest_lines)
    string(REGEX REPLACE "Test #[0-9]+: ([^ ]+) .* (Passed|Failed).*" "\\1: \\2" result_line "${line}")
    set(summary "${summary}${result_line}\n")
endforeach()

set(summary "${summary}\nGoogleTest individual test status:\n")
file(READ "${REPORT_DIR}/unit-results.xml" unit_xml)
string(REPLACE "<testcase " ";<testcase " testcase_blocks "${unit_xml}")
string(REPLACE "</testcase>" "</testcase>;" testcase_blocks "${testcase_blocks}")
foreach(block IN LISTS testcase_blocks)
    if(block MATCHES "<testcase name=\"([^\"]+)\"")
        set(test_name "${CMAKE_MATCH_1}")
        set(test_status Passed)
        if(block MATCHES "<failure")
            set(test_status Failed)
        endif()
        set(summary "${summary}${test_name}: ${test_status}\n")
    endif()
endforeach()

set(summary "${summary}\nDirect test status:\n")
set(summary "${summary}GoogleTest overall: ${unit_status}\n")
set(summary "${summary}Functional test: ${functional_status}\n")
set(summary "${summary}CTest overall: ${ctest_status}\n")
file(WRITE "${REPORT_DIR}/test-status.txt" "${summary}")

if(NOT OVERALL_STATUS STREQUAL PASS)
    message(FATAL_ERROR "Build or test collection failed; see ${LOG_DIR} and ${REPORT_DIR}")
endif()
