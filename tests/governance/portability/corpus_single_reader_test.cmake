# MG-913 governance.r7_corpus_single_reader: the recorded LLM data has one reader. A code file (*.py, *.cpp, *.h,
# *.cmake, CMakeLists.txt, *.ps1) under scripts/, src/, include/, tools/, tests/ or cmake/ that names the source list
# corpus_sources.json, or a file under scripts/experiments that names the recorded evidence folder (corpus.py's
# single_reader_violations rule), fails unless the allow-list below names it: corpus.py, the mg_core corpus sources,
# the studio corpus handler, the corpus tests and this check, and the the Paper v2 plan experiment tests that only skip when the
# local recorded sources are absent. Self-test: a planted second reader in WORK must fail. Only those folders are
# scanned (never out/).
#   cmake -DROOT=<repo> -DWORK=<dir> -P corpus_single_reader_test.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v ROOT WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "corpus_single_reader: pass -D${_v}=...")
    endif()
endforeach()

get_filename_component(ROOT "${ROOT}" ABSOLUTE)
get_filename_component(WORK "${WORK}" ABSOLUTE)
set(_allowed
    scripts/experiments/corpus.py
    include/midigenesis/analysis/corpus.h
    src/analysis/corpus.cpp
    src/analysis/corpus_attributes.cpp
    src/analysis/corpus_holdout.cpp
    src/analysis/corpus_taxonomy.cpp
    src/analysis/corpus_util.h
    src/cli/studio/studio_corpus.cpp
    tests/cli/studio/corpus/corpus_check.cpp
    tests/cli/studio/corpus/corpus_cli.cmake
    tests/governance/portability/corpus_single_reader_test.cmake
    # Experiment tests that name the source list only to skip when the local recorded sources are absent.
    tests/r6/e02/test_e02.py
    tests/r6/e07/test_e07.py
    tests/r6/e13/e13_fixture.py
    tests/r6/e29/test_e29.py
    tests/r6/e44/test_e44.py
    tests/r6/e56/test_e56.py
    tests/r6/e57/test_e57.py
    tests/r6/e58/test_e58.py
    # Platform and tooling entry harnesses (MG-930/933, MG-936, MG-947) that copy the source list into a planted fixture repository; they
    # never read the recorded sources.
    tests/r6/e02/test_e02_entry.py
    tests/r6/e13/test_e13_entry.py
    tests/r6/e29/test_e29_entry.py
    tests/r6/e57/test_e57_entry.py
    # Platform and tooling M3 harnesses (MG-939 E07 and E44) that copy the source list into a planted fixture repository in the same
    # way; they never read the recorded sources.
    tests/r6/e07/test_e07_entry.py
    tests/r6/e44/test_e44_entry.py
    # MG-974 (platform and tooling HC) converted corpus harnesses: they name the source list to compute the skip rule (missing local
    # sources) or to plant a sidecar in a fixture tree; recorded data is read only through `studio corpus`.
    tests/r6/corpus/r6_test_util.h
    tests/r6/corpus/r6_test_util.cpp
    tests/r6/corpus/corpus_loader_check.cpp
    tests/r6/corpus/corpus_census_check.cpp
    tests/r6/e13/e13_corpus_fixture.cpp
    # MG-976..982 (platform and tooling HD/HE) converted dry runs: they copy a synthetic source list into a planted root; they never
    # read the recorded sources.
    tests/r6/e02/test_e02_dry_run.cpp
    tests/r6/e04/test_e04_dry_run.cpp
    tests/r6/e07/test_e07_dry_run.cpp
    tests/r6/e29/test_e29_dry_run.cpp
    tests/r6/e44/test_e44_dry_run.cpp
    tests/r6/e56/test_e56_dry_run.cpp
    tests/r6/e57/test_e57_dry_run.cpp
    tests/r6/e58/test_e58_dry_run.cpp
    # MG-1022 (reengineering backlog F07-4) explicit-input test: copies the planted fixture's source list into two synthetic roots;
    # it never reads the recorded sources.
    tests/cli/r8_explicit_inputs.cmake)

# scan(<root> <out var>): the repository-relative files that break the rule.
function(scan root out)
    set(_bad "")
    set(_globs "")
    foreach(_dir scripts src include tools tests cmake)
        foreach(_ext py cpp h cmake ps1)
            list(APPEND _globs "${root}/${_dir}/*.${_ext}")
        endforeach()
        list(APPEND _globs "${root}/${_dir}/CMakeLists.txt")
    endforeach()
    file(GLOB_RECURSE _files LIST_DIRECTORIES false ${_globs})
    file(GLOB_RECURSE _exp LIST_DIRECTORIES false "${root}/scripts/experiments/*")
    list(APPEND _files ${_exp})
    list(REMOVE_DUPLICATES _files)
    list(SORT _files)
    foreach(_f IN LISTS _files)
        file(RELATIVE_PATH _rel "${root}" "${_f}")
        if(_rel MATCHES "__pycache__" OR _rel IN_LIST _allowed OR _rel STREQUAL "scripts/experiments/corpus_sources.json")
            continue()
        endif()
        file(READ "${_f}" _text)
        set(_hit FALSE)
        string(FIND "${_text}" "corpus_sources.json" _at)
        if(NOT _at EQUAL -1 AND NOT _rel MATCHES "^tests/fixtures/" AND _rel MATCHES "(\.(py|cpp|h|cmake|ps1)|/CMakeLists\.txt)$")
            set(_hit TRUE)
        endif()
        if(_rel MATCHES "^scripts/experiments/")
            # corpus.py EVIDENCE_RE: \.autonomy[\\/]+evidence  or  ".autonomy", "evidence"
            if(_text MATCHES "\\.autonomy[\\\\/]+evidence" OR _text MATCHES "[\"']\\.autonomy[\"'][ \t]*,[ \t]*[\"']evidence[\"']")
                set(_hit TRUE)
            endif()
        endif()
        if(_hit)
            list(APPEND _bad "${_rel}")
        endif()
    endforeach()
    set(${out} "${_bad}" PARENT_SCOPE)
endfunction()

set(_failures 0)
# Self-test: two planted second readers fail, a plain file does not.
file(REMOVE_RECURSE "${WORK}")
file(WRITE "${WORK}/plant/scripts/experiments/second.py" "open('scripts/experiments/corpus_sources.json')\n")
file(WRITE "${WORK}/plant/scripts/experiments/third.py" "ROOT = Path('.autonomy') / 'evidence'\nX = ('.autonomy', 'evidence')\n")
file(WRITE "${WORK}/plant/src/analysis/other.cpp" "// reads scripts/experiments/corpus_sources.json too\n")
file(WRITE "${WORK}/plant/src/analysis/plain.cpp" "int x = 0;\n")
scan("${WORK}/plant" _planted)
set(_want "scripts/experiments/second.py;scripts/experiments/third.py;src/analysis/other.cpp")
if(NOT _planted STREQUAL _want)
    message("FAIL self-test: planted second readers found as [${_planted}], want [${_want}]")
    math(EXPR _failures "${_failures} + 1")
endif()
scan("${ROOT}" _found)
foreach(_f IN LISTS _found)
    message("FAIL ${_f} names the recorded corpus sources; read them through `studio corpus` (src/analysis/corpus.cpp) instead")
    math(EXPR _failures "${_failures} + 1")
endforeach()
if(_failures)
    message(FATAL_ERROR "r7_corpus_single_reader: ${_failures} problem(s)")
endif()
message("r7_corpus_single_reader: OK")
