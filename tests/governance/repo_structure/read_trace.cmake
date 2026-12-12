# MG-1006 (reengineering backlog R8F05-AC03) CTest governance.r8_read_trace_fixture (judged by its exit code).
#   cmake -DREPO_CHECK=<mg_repo_check> -DFIXTURE=<mg_r8_read_trace_fixture> -DSOURCE=<repo root> -DWORK=<dir>
#         -P read_trace.cmake
# Runs the fixture program with MG_TRACE_READS set; the program builds a docs path from argument parts at run time.
# Then `mg_repo_check read-trace` must list that read as dynamic-only for the fixture reader, report a listed reader
# without a trace line as `not traced`, and print no checkout path. Starts no network connection; takes no timing.
cmake_minimum_required(VERSION 3.25)
foreach(v REPO_CHECK FIXTURE SOURCE WORK)
    if(NOT ${v})
        message(FATAL_ERROR "r8_read_trace: ${v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
# The tracked docs file is named only in pieces here, so neither this driver nor the fixture source holds its path.
set(ENV{MG_TRACE_READS} "${WORK}/trace.tsv")
execute_process(COMMAND "${FIXTURE}" "${SOURCE}" "do" "cs/READ" "ME.md" RESULT_VARIABLE rc OUTPUT_VARIABLE out
                ERROR_VARIABLE err)
unset(ENV{MG_TRACE_READS})
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "r8_read_trace: the fixture program exited with ${rc}: ${out}${err}")
endif()
execute_process(COMMAND "${REPO_CHECK}" read-trace --root "${SOURCE}" --trace "${WORK}/trace.tsv"
                        --reader "read_trace_fixture=tests/governance/repo_structure/read_trace_fixture.cpp"
                        --reader "idle_reader=tests/governance/repo_structure/read_trace.cmake" --out "${WORK}/out"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "r8_read_trace: mg_repo_check read-trace exited with ${rc}: ${out}${err}")
endif()
file(READ "${WORK}/out/reads.tsv" reads)
file(READ "${WORK}/out/summary.txt" summary)
string(CONCAT want_dyn "read_trace_fixture\t" "do" "cs/READ" "ME.md\tok\tyes")
if(NOT reads MATCHES "(^|\n)${want_dyn}\n")
    message(FATAL_ERROR "r8_read_trace: the run-time docs read is not listed as dynamic-only:\n${reads}")
endif()
if(NOT reads MATCHES "(^|\n)idle_reader\t-\tnot traced\t-\n")
    message(FATAL_ERROR "r8_read_trace: the idle reader is not reported as not traced:\n${reads}")
endif()
string(FIND "${reads}${summary}${out}" "${SOURCE}" leak)
if(NOT leak EQUAL -1)
    message(FATAL_ERROR "r8_read_trace: an output names the checkout path")
endif()
message(STATUS "r8_read_trace: OK (dynamic-only read found, idle reader not traced)")
