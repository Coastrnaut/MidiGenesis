cmake_minimum_required(VERSION 3.25)
# MG-1933 AC-1: `mg_evidence tables drift` accepts valid r6 markers and fails when a marked number differs from its
# recorded table; it reads and never edits. Planted copies only: the real manuscript (docs/lab/paper, research-owned) is
# read, copied into WORK with markers for the committed fixture tables (tests/r6/paper/drift/fixtures/tables), and never
# written.
#   cmake -DEVIDENCE=<mg_evidence> -DREPO=<source root> -DWORK=<scratch> -P drift_markers_test.cmake
# DRF-017 markers present and matching: the marked copy is clean, coverage 1, no warning, 19 numbers and 2 tables
# DRF-031 the copy with one marked number changed drifts
# DRF-032 the copy with one cell of a marked table changed drifts
# DRF-030 the real manuscript as it is: no marker -> clean, coverage 0, the no-marker warning; markers -> reported only
#         (the rendered tables of record are not committed, so they are not judged here)
# DRF-018 the real manuscript and every table file have the same bytes after the runs
# Prints "r8_drift_markers: OK checks=N"; any failure prints "FAIL drift_markers: ..." and ends with FATAL_ERROR.
foreach(v EVIDENCE REPO WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "drift_markers_test: -D${v}= is required")
    endif()
endforeach()
set(MS "${REPO}/docs/lab/paper/manuscript.md")
set(TABLES "${REPO}/tests/r6/paper/drift/fixtures/tables")
set(_checks 0)
set(_failures 0)
macro(check id msg)
    math(EXPR _checks "${_checks} + 1")
    if(NOT (${ARGN}))
        message("FAIL drift_markers: ${id} ${msg}")
        math(EXPR _failures "${_failures} + 1")
    endif()
endmacro()

# drift(<prefix> <manuscript>): runs the check; sets <prefix>_rc, <prefix>_outcome, <prefix>_ratio, <prefix>_warnings,
# <prefix>_numbers, <prefix>_tables, <prefix>_marked.
function(drift p ms)
    execute_process(COMMAND "${EVIDENCE}" tables drift --root "${REPO}" --manuscript "${ms}" --tables "${TABLES}"
                    OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE r TIMEOUT 120)
    set(${p}_rc "${r}" PARENT_SCOPE)
    foreach(pair "outcome;outcome" "ratio;coverage;ratio" "marked;coverage;marked" "numbers;regions;numbers"
                 "tables;regions;tables")
        list(POP_FRONT pair name)
        string(JSON v ERROR_VARIABLE err GET "${o}" ${pair})
        if(err)
            set(v "<missing>")
        endif()
        set(${p}_${name} "${v}" PARENT_SCOPE)
    endforeach()
    string(JSON w ERROR_VARIABLE err GET "${o}" warnings)
    string(REGEX REPLACE "[ \n]" "" w "${w}")
    set(${p}_warnings "${w}" PARENT_SCOPE)
endfunction()

# Hashes of every input before any run (DRF-018).
file(GLOB table_files "${TABLES}/*.md")
set(before "")
foreach(f "${MS}" ${table_files})
    file(SHA256 "${f}" h)
    string(APPEND before "${f}=${h}\n")
endforeach()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(READ "${MS}" real)
string(REPLACE "\r\n" "\n" real "${real}")
set(head "\n## 5. Results\n")
string(FIND "${real}" "${head}" at)
check(DRF-017 "'## 5. Results' is in the manuscript" at GREATER -1)

# The planted block: the two fixture tables verbatim and one sentence per inline number of numbers.md.
set(block "\n<!-- r6:results-section -->\nThe planted results below are synthetic and labelled as such; they are not results of record.\n\n")
foreach(t results-summary topic)
    file(READ "${TABLES}/${t}.md" frag)
    string(REPLACE "\r\n" "\n" frag "${frag}")
    string(REGEX REPLACE "\n+$" "" frag "${frag}")
    string(APPEND block "${frag}\n\n")
endforeach()
file(STRINGS "${TABLES}/numbers.md" nums REGEX "^- [^:]+: <!-- r6:num ")
set(n 0)
foreach(line IN LISTS nums)
    if(line MATCHES "^- ([^:]+): <!-- r6:num ([^ ]+) -->(.*)$")
        string(APPEND block "The value of ${CMAKE_MATCH_1} is <!-- r6:num ${CMAKE_MATCH_2} -->${CMAKE_MATCH_3} in this planted row.\n")
        math(EXPR n "${n} + 1")
    endif()
endforeach()
check(DRF-017 "numbers.md gives 19 inline numbers (got ${n})" n EQUAL 19)
string(APPEND block "<!-- /r6:results-section -->\n")
string(LENGTH "${head}" hl)
math(EXPR cut "${at} + ${hl}")
string(SUBSTRING "${real}" 0 ${cut} pre)
string(SUBSTRING "${real}" ${cut} -1 post)
set(marked "${pre}${block}${post}")

# DRF-017: markers present and matching.
file(WRITE "${WORK}/marked.md" "${marked}")
drift(m "${WORK}/marked.md")
check(DRF-017 "exit ${m_rc}" m_rc EQUAL 0)
check(DRF-017 "outcome ${m_outcome}" m_outcome STREQUAL "clean")
check(DRF-017 "coverage ratio ${m_ratio}" m_ratio EQUAL 1)
check(DRF-017 "warnings ${m_warnings}" m_warnings STREQUAL "[]")
check(DRF-017 "regions ${m_numbers} numbers, ${m_tables} tables" m_numbers EQUAL 19 AND m_tables EQUAL 2)

# DRF-031: one marked number changed.
string(REPLACE "E-01/estimate -->0.123 in this planted row" "E-01/estimate -->0.124 in this planted row" num "${marked}")
check(DRF-031 "planted number edit applied" NOT num STREQUAL marked)
file(WRITE "${WORK}/number.md" "${num}")
drift(d "${WORK}/number.md")
check(DRF-031 "exit ${d_rc}" d_rc EQUAL 0)
check(DRF-031 "outcome ${d_outcome}" d_outcome STREQUAL "drift")

# DRF-032: one cell of a marked table changed.
string(REPLACE "| E07 | support | 0.500 | [0.38, 0.62] | 183 |" "| E07 | support | 0.501 | [0.38, 0.62] | 183 |" cell "${marked}")
check(DRF-032 "planted cell edit applied" NOT cell STREQUAL marked)
file(WRITE "${WORK}/cell.md" "${cell}")
drift(t "${WORK}/cell.md")
check(DRF-032 "exit ${t_rc}" t_rc EQUAL 0)
check(DRF-032 "outcome ${t_outcome}" t_outcome STREQUAL "drift")

# DRF-030: the real manuscript as it is.
drift(r "${MS}")
check(DRF-030 "exit ${r_rc}" r_rc EQUAL 0)
string(FIND "${real}" "<!-- r6:" has)
if(has EQUAL -1)
    check(DRF-030 "outcome ${r_outcome}" r_outcome STREQUAL "clean")
    check(DRF-030 "coverage ratio ${r_ratio}" r_ratio EQUAL 0)
    set(want_w "[\"nor6markerinthemanuscript\"]")
    check(DRF-030 "warnings ${r_warnings}" r_warnings STREQUAL want_w)
else()
    message("DRF-030 real manuscript has ${r_marked} marked values (not judged: the tables of record are not committed)")
endif()

# DRF-018: nothing changed.
set(after "")
foreach(f "${MS}" ${table_files})
    file(SHA256 "${f}" h)
    string(APPEND after "${f}=${h}\n")
endforeach()
check(DRF-018 "the manuscript or a table file changed" before STREQUAL after)

if(_failures GREATER 0)
    message(FATAL_ERROR "r8_drift_markers: ${_failures} of ${_checks} checks failed")
endif()
message("r8_drift_markers: OK checks=${_checks}")
