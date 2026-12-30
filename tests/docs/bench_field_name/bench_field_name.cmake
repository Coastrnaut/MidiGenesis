# MG-1909: docs.bench_field_name. The benchmark document must say what its two values named "accepted" mean.
# The check runs on the real document and then on planted copies that each lack one statement.
# Script mode: cmake -DSRC=<repo root> -DWORK=<folder for the copies> -P bench_field_name.cmake
cmake_minimum_required(VERSION 3.25)

if(NOT CMAKE_SCRIPT_MODE_FILE)
    add_test(NAME docs.bench_field_name COMMAND ${CMAKE_COMMAND} "-DSRC=${PROJECT_SOURCE_DIR}"
        "-DWORK=${CMAKE_BINARY_DIR}/docs/bench_field_name" -P "${CMAKE_CURRENT_LIST_FILE}")
    set_tests_properties(docs.bench_field_name PROPERTIES LABELS docs TIMEOUT 60)
    return()
endif()

# The former comparative-tuning benchmark page is a part of the metrics studies page since MG-3459 (amendment 008).
set(_document "${SRC}/docs/lab/engineering/metrics-studies/studies.md")
set(_statements
    "In a cell, `accepted` counts the refinement proposals the search kept."
    "It is not a number of accepted songs, and arms without refinement have 0."
    "Inside `turns` (cells of model arms), `accepted` is a yes/no value: this plan answer passed its checks.")

# Sets `result` to what is wrong with the document `file`, or to an empty text. Line breaks count as spaces.
function(missing_statement file result)
    set(${result} "" PARENT_SCOPE)
    if(NOT EXISTS "${file}")
        set(${result} "${file}: the document is missing" PARENT_SCOPE)
        return()
    endif()
    file(READ "${file}" text)
    string(REPLACE "\r\n" "\n" text "${text}")
    string(REPLACE "\n" " " text "${text}")
    foreach(statement IN LISTS _statements)
        string(FIND "${text}" "${statement}" at)
        if(at EQUAL -1)
            set(${result} "${file}: missing statement: ${statement}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
endfunction()

missing_statement("${_document}" problem)
if(problem)
    message(FATAL_ERROR "bench_field_name: ${problem}")
endif()

# FR-003: the two fields carry the same explanation where they are defined. The comment marks and line breaks are taken out first.
file(READ "${SRC}/include/midigenesis/evolution/comparative_benchmark.h" _header)
string(REGEX REPLACE "[ \t\r\n]*\n[ \t]*//[ \t]*" " " _header "${_header}")
function(header_says text)
    string(FIND "${_header}" "${text}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "bench_field_name: comparative_benchmark.h does not say: ${text}")
    endif()
endfunction()
header_says("`accepted` counts the refinement proposals the search kept. It is not a number of accepted songs")
header_says("arms without refinement have 0.")
header_says("yes/no: this plan answer passed its checks (Cell::accepted is a count)")

# Planted copies: one without each statement, and no document at all.
file(READ "${_document}" good)
string(REPLACE "\r\n" "\n" good "${good}")
string(REPLACE "\n" " " good "${good}")
foreach(statement IN LISTS _statements)
    string(REPLACE "${statement}" "" bad "${good}")
    file(WRITE "${WORK}/copy.md" "${bad}")
    missing_statement("${WORK}/copy.md" problem)
    if(NOT problem STREQUAL "${WORK}/copy.md: missing statement: ${statement}")
        message(FATAL_ERROR "bench_field_name: a copy without one statement gave '${problem}', expected: ${statement}")
    endif()
endforeach()
missing_statement("${WORK}/no-such-document.md" problem)
if(NOT problem STREQUAL "${WORK}/no-such-document.md: the document is missing")
    message(FATAL_ERROR "bench_field_name: a missing document gave '${problem}'")
endif()
message("bench_field_name: OK")
