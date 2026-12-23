# MG-4063 cli.mgl_import_abc_text_after_tune: through `midigenesis mgl import`, the first empty line after K: ends an ABC
# tune. Text after it is left out and named, never read as notes; a second X: after the end is refused and nothing is
# written (specs/4063-mg-4063-abc-text-after-tune/contracts/abc-tune-end.md).
# cmake -DEXE=<midigenesis> -DDIR=<work dir> -P mgl_import_abc_end.cmake
cmake_minimum_required(VERSION 3.25)
function(run expect)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT "${rc}" STREQUAL "${expect}")
        message(FATAL_ERROR "exit ${rc}, expected ${expect}: ${ARGN}\nstdout:\n${out}\nstderr:\n${err}")
    endif()
    set(LAST_OUT "${out}${err}" PARENT_SCOPE)
endfunction()
# The verdict that the real run and the planted fault both go through: the plan compiles to the tune's five notes and
# the report names the one left-out line.
function(ends_tune compiled report result)
    if(compiled MATCHES "notes=5 " AND report MATCHES "1 line\\(s\\) of text after the tune left out, first in line 8")
        set(${result} TRUE PARENT_SCOPE)
    else()
        set(${result} FALSE PARENT_SCOPE)
    endif()
endfunction()
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
set(TUNE "X:1\nT:T\nM:4/4\nL:1/4\nK:C\nC D E F | G4 |]\n")
file(WRITE "${DIR}/plain.abc" "${TUNE}")
file(WRITE "${DIR}/text.abc" "${TUNE}\nLearned at the old band\n")

# User Story 1: the text after the tune is named and not read.
run(0 mgl import "${DIR}/text.abc" --out "${DIR}/text.mgl")
set(report "${LAST_OUT}")
run(0 mgl compile "${DIR}/text.mgl" --out "${DIR}/text.mid")
ends_tune("${LAST_OUT}" "${report}" ok)
if(NOT ok)
    message(FATAL_ERROR "the text after the tune was read or not named:\n${report}\n${LAST_OUT}")
endif()
run(0 mgl import "${DIR}/plain.abc" --out "${DIR}/plain.mgl")
if(LAST_OUT MATCHES "after the tune")
    message(FATAL_ERROR "a tune with no text after it reports left-out text:\n${LAST_OUT}")
endif()
file(READ "${DIR}/text.mgl" with_text)
file(READ "${DIR}/plain.mgl" without_text)
if(NOT with_text STREQUAL without_text)
    message(FATAL_ERROR "the text after the tune changed the plan")
endif()

# User Story 2: a second tune after the end is refused at its X: line, with or without text before it.
file(WRITE "${DIR}/two.abc" "${TUNE}\nX:2\nK:C\nC4 |]\n")
file(WRITE "${DIR}/two_text.abc" "${TUNE}\nsome text\nX:2\nK:C\nC4 |]\n")
foreach(pair "two|line 8" "two_text|line 9")
    string(REPLACE "|" ";" pair "${pair}")
    list(GET pair 0 name)
    list(GET pair 1 where)
    run(4 mgl import "${DIR}/${name}.abc" --out "${DIR}/${name}.mgl" --project "${DIR}/${name}.mgproj")
    if(NOT LAST_OUT MATCHES "a second tune starts here; import one tune per file" OR NOT LAST_OUT MATCHES "${where}"
       OR EXISTS "${DIR}/${name}.mgl" OR EXISTS "${DIR}/${name}.mgproj")
        message(FATAL_ERROR "${name}.abc: the second tune was not refused at ${where}, or a file was written:\n${LAST_OUT}")
    endif()
endforeach()

# Planted text-as-notes: the result the old rule gave (the ten notes of the text read beside the tune's five, no note)
# must fail the same verdict.
ends_tune("wrote x tracks=1 notes=15 bars=4" "" planted)
if(planted)
    message(FATAL_ERROR "the verdict accepts the planted fault text-as-notes")
endif()
message(STATUS "mgl_import_abc_end: OK")
