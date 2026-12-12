# MG-1010 (reengineering backlog F06-b, R8F06-AC04): musical baseline on development input. CTest governance.r8_musical_baseline
# uses MODE=test.
#   cmake -DMODE=record|test -DCLI=<midigenesis> -DORACLE=<mg_oracle_smf> -DREPO_CHECK=<mg_repo_check>
#         -DSOURCE=<repo root> -DOUT=<dir> -P musical_baseline.cmake
# record: generates each case of tests/governance/repo_structure/musical_baseline/cases.tsv once, offline (no provider, no network,
# no holdout, no registered input), with its preset, seed 2026 and the requested tempo and key; dumps each file with the
# independent SMF reader (MG-861 oracle `--dump`, not the product's reader); writes the build identity (`--version
# --json` and the binary's SHA-256) and runs `mg_repo_check musical-baseline` on the dumps. The record states the
# deviations from the request only: no score, and `not auditioned`.
# test: record twice and require byte-identical records; require every case `measured`, the listener scope line, no
# score/rank/grade, no checkout or work path; and require status.tsv to list AC04 measured and AC05/AC06
# `not evaluated`, each row `needs_review yes` (sign-off later under Q-R8-2). No DAW host, no RC1 data, no timing.
cmake_minimum_required(VERSION 3.25)
foreach(v MODE CLI ORACLE REPO_CHECK SOURCE OUT)
    if(NOT ${v})
        message(FATAL_ERROR "r8_musical_baseline: ${v} is required")
    endif()
endforeach()
set(M "${SOURCE}/tests/governance/repo_structure/musical_baseline")

# mb_record(<dir> <result var> <stdout var>)
function(mb_record dir rcvar outvar)
    file(REMOVE_RECURSE "${dir}")
    file(MAKE_DIRECTORY "${dir}/songs" "${dir}/dumps")
    execute_process(COMMAND "${CLI}" --version --json OUTPUT_VARIABLE ver RESULT_VARIABLE vrc ERROR_QUIET TIMEOUT 120)
    string(STRIP "${ver}" ver)
    file(SHA256 "${CLI}" bin)
    file(WRITE "${dir}/identity.txt" "${ver}\n${bin}\n")
    file(STRINGS "${M}/cases.tsv" lines)
    foreach(line IN LISTS lines)
        if(line MATCHES "^#" OR line MATCHES "^case\t")
            continue()
        endif()
        string(REPLACE "\t" ";" f "${line}")
        list(LENGTH f n)
        if(NOT n EQUAL 4)
            continue()  # the check reports malformed rows as input errors
        endif()
        list(GET f 0 c)
        list(GET f 1 preset)
        list(GET f 2 tempo)
        list(GET f 3 key)
        set(mid "${dir}/songs/${c}.mid")
        execute_process(COMMAND "${CLI}" generate --preset "${preset}" --seed 2026 --tempo "${tempo}" --key "${key}"
                                --out "${mid}"
                        RESULT_VARIABLE grc OUTPUT_QUIET ERROR_QUIET TIMEOUT 300)
        if(grc EQUAL 0 AND EXISTS "${mid}")
            execute_process(COMMAND "${ORACLE}" --dump "${mid}" OUTPUT_FILE "${dir}/dumps/${c}.json"
                            RESULT_VARIABLE orc ERROR_QUIET TIMEOUT 120)
            if(NOT orc EQUAL 0)
                file(REMOVE "${dir}/dumps/${c}.json")
            endif()
        else()
            message(NOTICE "r8_musical_baseline: generate failed for ${c} (exit ${grc})")
        endif()
    endforeach()
    execute_process(COMMAND "${REPO_CHECK}" musical-baseline --cases "${M}/cases.tsv" --dumps "${dir}/dumps"
                            --identity "${dir}/identity.txt" --out "${dir}"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE so ERROR_VARIABLE se TIMEOUT 300)
    set(${rcvar} "${rc}" PARENT_SCOPE)
    set(${outvar} "${so}${se}" PARENT_SCOPE)
endfunction()

mb_record("${OUT}/a" rc_a out_a)
message(NOTICE "${out_a}")
if(MODE STREQUAL "record")
    if(NOT rc_a EQUAL 0)
        message(FATAL_ERROR "r8_musical_baseline: musical-baseline exit ${rc_a}")
    endif()
    return()
endif()
if(NOT MODE STREQUAL "test")
    message(FATAL_ERROR "r8_musical_baseline: MODE must be record or test")
endif()

set(FAILS 0)
macro(fail text)
    message(NOTICE "FAIL ${text}")
    math(EXPR FAILS "${FAILS} + 1")
endmacro()

if(NOT rc_a EQUAL 0 OR NOT out_a MATCHES "musical baseline: OK cases=5 measured=5")
    fail("first record: exit ${rc_a}")
endif()
mb_record("${OUT}/b" rc_b out_b)
file(READ "${OUT}/a/musical_baseline.tsv" ra)
if(EXISTS "${OUT}/b/musical_baseline.tsv")
    file(READ "${OUT}/b/musical_baseline.tsv" rb)
else()
    set(rb "")
endif()
if(NOT ra STREQUAL rb)
    fail("the two records differ")
endif()
if(NOT ra MATCHES "\n# listener_scope not auditioned [(]no listening in this baseline[)]\n")
    fail("listener scope line missing")
endif()
if(ra MATCHES "score|rank|grade")
    fail("record carries a score, rank or grade")
endif()
foreach(c lofi_hiphop pop rnb rock trap)
    if(NOT ra MATCHES "\n${c}\t[^\n]*\tmeasured\n")
        fail("case ${c} is not measured")
    endif()
endforeach()
foreach(p "${SOURCE}" "${OUT}")
    string(FIND "${ra}${out_a}" "${p}" at)
    if(NOT at EQUAL -1)
        fail("record or output holds a checkout or work path")
    endif()
endforeach()

file(READ "${M}/status.tsv" st)
foreach(want "\nR8F06-AC04\tmeasured\t[^\n]*\tyes\n" "\nR8F06-AC05\tnot evaluated\t[^\n]+\tyes\n"
             "\nR8F06-AC06\tnot evaluated\t[^\n]+\tyes\n")
    if(NOT st MATCHES "${want}")
        fail("status.tsv lacks a row matching ${want}")
    endif()
endforeach()
string(REGEX MATCHALL "\nR8F06-AC0[0-9]\t" rows "${st}")
list(LENGTH rows nrows)
string(REGEX MATCHALL "\tyes\n" yes "${st}")
list(LENGTH yes nyes)
if(NOT nrows EQUAL 3 OR NOT nyes EQUAL 3)
    fail("status.tsv must hold exactly AC04..AC06, each needs_review yes")
endif()

if(FAILS GREATER 0)
    message(FATAL_ERROR "r8_musical_baseline: ${FAILS} failure(s)")
endif()
message(NOTICE "r8_musical_baseline: OK (5 cases measured from the independent reader, byte-identical rerun, "
               "not auditioned, no score; AC05/AC06 not evaluated, all rows need review)")
