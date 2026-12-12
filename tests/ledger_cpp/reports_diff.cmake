# Fixed expected-output test for the generated ledger pages (MG-839, R6-263; MG-870; CTest
# governance.r6_ledger_cpp_evidence_diff). For the pinned ledger and every planted variant (cases/reports/*.cmake, same
# convention as ledger_cases.cmake: edit `doc`), mg_ledger writes on a scratch copy
#   feature-evidence.md                 mg_ledger evidence --out
#   owner-review.md                     mg_ledger owner-review --write --out
#   baseline.md + reconciliation.json   mg_ledger baseline report --root <copy>
# and the exit codes and the SHA-256 of the four files are compared with the case's fixture under
# EXPECTED/reports/<case>.txt. The fixtures were recorded on the pinned commit right after a differential run in which
# the retired Python generators wrote the same four files for every case (parity record:
# specs/870-mg-870-retire-ledger-py-and-feature-evidence-py/parity.md; the page headers then changed from the Python
# command names to `mg_ledger evidence` / `mg_ledger owner-review --write`, the only recorded difference). The pages are
# generated on a skeleton of the pinned commit's tree (below), and the check and print modes run on the pages of the
# unmodified case, so no commit after the pin changes the result. cmake -P; CMake only (portable rule).
#
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> -DEXPECTED=<fixture root> [-DLEDGER_REV=<rev>]
#   [-DCASES=<a.cmake|b.cmake...>] [-DREPORT=<md>] [-DRECORD=ON]
cmake_minimum_required(VERSION 3.28)
foreach(_v MG_LEDGER REPO SCRATCH EXPECTED)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        message(FATAL_ERROR "reports_diff.cmake: -D${_v}= is required")
    endif()
endforeach()
# Off Windows only POSIX variants are recorded (-DRECORD=ON -DRECORD_SUFFIX=.posix); the shared fixtures are
# recorded on Windows and never change on another host (chore C47b-7).
if(DEFINED RECORD_SUFFIX AND NOT "${RECORD_SUFFIX}" STREQUAL "")
    if(NOT RECORD_SUFFIX STREQUAL ".posix" OR NOT RECORD OR CMAKE_HOST_WIN32)
        message(FATAL_ERROR "reports_diff.cmake: -DRECORD_SUFFIX=.posix needs -DRECORD=ON and a non-Windows host")
    endif()
else()
    set(RECORD_SUFFIX "")
    if(RECORD AND NOT CMAKE_HOST_WIN32)
        message(FATAL_ERROR "reports_diff.cmake: off Windows record POSIX variants only (-DRECORD_SUFFIX=.posix)")
    endif()
endif()
set(_cases "")
if(DEFINED CASES AND NOT "${CASES}" STREQUAL "")
    string(REPLACE "|" ";" _cases "${CASES}")
endif()
file(REMOVE_RECURSE "${SCRATCH}")
file(MAKE_DIRECTORY "${SCRATCH}")
if(DEFINED LEDGER_REV AND NOT LEDGER_REV STREQUAL "")
    execute_process(COMMAND git -C "${REPO}" show "${LEDGER_REV}:.autonomy/ledger.json" OUTPUT_FILE "${SCRATCH}/base.json"
        RESULT_VARIABLE _rc ERROR_VARIABLE _err TIMEOUT 120)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "reports_diff.cmake: the ledger at ${LEDGER_REV} is not readable (full history needed): ${_err}")
    endif()
    file(READ "${SCRATCH}/base.json" _base_doc)
else()
    file(READ "${REPO}/.autonomy/ledger.json" _base_doc)
endif()
execute_process(COMMAND git -C "${REPO}" rev-parse HEAD OUTPUT_VARIABLE HEAD OUTPUT_STRIP_TRAILING_WHITESPACE TIMEOUT 60)

# The evidence page looks at the tree it is generated in: spec folders become links when they exist, cited files are
# linked or marked missing, and test names resolve through tests/CMakeLists.txt and tests/*/CMakeLists.txt. With
# -DLEDGER_REV the cases therefore run on a skeleton of that commit's tree: every tracked file as an empty file, the
# CMakeLists.txt files under tests/ with their content, and a `.git` marker, so commits after the pin (a new spec
# folder, a moved test) never change a fixture. Without LEDGER_REV the working tree is the root.
set(_page_root "${REPO}")
if(DEFINED LEDGER_REV AND NOT LEDGER_REV STREQUAL "")
    set(_page_root "${SCRATCH}/pinned-root")
    execute_process(COMMAND git -C "${REPO}" ls-tree -r --name-only "${LEDGER_REV}" OUTPUT_VARIABLE _files
        RESULT_VARIABLE _rc TIMEOUT 120)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "reports_diff.cmake: git ls-tree ${LEDGER_REV} failed")
    endif()
    string(REGEX REPLACE "\n$" "" _files "${_files}")
    string(REPLACE "\n" ";" _files "${_files}")
    set(_dirs "${_page_root}")
    set(_lists "")
    foreach(_f IN LISTS _files)
        get_filename_component(_d "${_f}" DIRECTORY)
        list(APPEND _dirs "${_page_root}/${_d}")
        if(_f MATCHES "^tests/([^/]+/)?CMakeLists\.txt$")
            list(APPEND _lists "${_f}")
        endif()
    endforeach()
    list(REMOVE_DUPLICATES _dirs)
    file(MAKE_DIRECTORY ${_dirs})
    list(TRANSFORM _files PREPEND "${_page_root}/")
    file(TOUCH ${_files})
    foreach(_f IN LISTS _lists)
        execute_process(COMMAND git -C "${REPO}" show "${LEDGER_REV}:${_f}" OUTPUT_FILE "${_page_root}/${_f}"
            RESULT_VARIABLE _rc TIMEOUT 60)
        if(NOT _rc EQUAL 0)
            message(FATAL_ERROR "reports_diff.cmake: ${_f} at ${LEDGER_REV} is not readable")
        endif()
    endforeach()
    file(WRITE "${_page_root}/.git" "")
endif()

set(_rows "")
set(_failures "")
set(_ncases 0)

function(_mg_hash file out)
    if(EXISTS "${file}")
        file(SHA256 "${file}" h)
    else()
        set(h "missing")
    endif()
    set(${out} "${h}" PARENT_SCOPE)
endfunction()

function(_mg_case case_file)
    if(case_file STREQUAL "")
        set(name "real")
    else()
        get_filename_component(name "${case_file}" NAME_WE)
    endif()
    math(EXPR n "${_ncases} + 1")
    set(_ncases ${n} PARENT_SCOPE)
    set(CASE_DIR "${SCRATCH}/${name}")
    set(doc "${_base_doc}")
    if(NOT case_file STREQUAL "")
        include("${case_file}")
    endif()
    set(cpp "${CASE_DIR}/cpp")
    file(MAKE_DIRECTORY "${cpp}/.autonomy/baseline")
    file(WRITE "${cpp}/.autonomy/ledger.json" "${doc}")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env "MG_LEDGER_PATH=${cpp}/.autonomy/ledger.json"
            "${MG_LEDGER}" --root "${_page_root}" evidence --out "${cpp}/feature-evidence.md"
        WORKING_DIRECTORY "${REPO}" RESULT_VARIABLE rc1 OUTPUT_VARIABLE o1 ERROR_VARIABLE e1 TIMEOUT 600)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env "MG_LEDGER_PATH=${cpp}/.autonomy/ledger.json"
            "${MG_LEDGER}" --root "${_page_root}" owner-review --write --out "${cpp}/owner-review.md"
        WORKING_DIRECTORY "${REPO}" RESULT_VARIABLE rc2 OUTPUT_VARIABLE o2 ERROR_VARIABLE e2 TIMEOUT 600)
    execute_process(COMMAND "${MG_LEDGER}" --root "${REPO}" baseline report --root "${cpp}"
        WORKING_DIRECTORY "${REPO}" RESULT_VARIABLE rc3 OUTPUT_VARIABLE o3 ERROR_VARIABLE e3 TIMEOUT 600)
    set(fp "exit evidence ${rc1}, owner-review ${rc2}, baseline report ${rc3}\n")
    set(cells "")
    foreach(f feature-evidence.md owner-review.md tests/resources/generated/engineering/rounds/round2/baseline.md
              .autonomy/baseline/reconciliation.json)
        _mg_hash("${cpp}/${f}" h)
        string(APPEND fp "file ${f}: sha256 ${h}\n")
        string(SUBSTRING "${h}" 0 16 h16)
        set(cells "${cells} `${h16}` |")
    endforeach()
    set(problems "")
    set(fixture "${EXPECTED}/reports/${name}.txt")
    if(NOT CMAKE_HOST_WIN32)  # POSIX variant <case>.posix.txt when it exists (chore C47b-7, see ledger_cases.cmake)
        string(REGEX REPLACE "\\.txt$" ".posix.txt" _posix_fixture "${fixture}")
        if((RECORD AND RECORD_SUFFIX STREQUAL ".posix") OR (NOT RECORD AND EXISTS "${_posix_fixture}"))
            set(fixture "${_posix_fixture}")
        endif()
    endif()
    if(RECORD)
        file(WRITE "${fixture}" "${fp}")
    elseif(NOT EXISTS "${fixture}")
        list(APPEND problems "no fixture ${fixture} (record it with -DRECORD=ON)")
    else()
        file(READ "${fixture}" want)
        string(REPLACE "\r\n" "\n" want "${want}")
        if(NOT want STREQUAL fp)
            file(WRITE "${CASE_DIR}/actual.txt" "${fp}")
            list(APPEND problems "differs from the fixture (actual: ${CASE_DIR}/actual.txt; stderr: ${e1}${e2}${e3})")
        endif()
    endif()
    if(problems)
        list(JOIN problems "; " p)
        message(STATUS "CASE ${name}: DIFFERENT ${p}")
        set(verdict "DIFFERENT")
        set(_failures ${_failures} ${name} PARENT_SCOPE)
    else()
        message(STATUS "CASE ${name}: SAME")
        set(verdict "SAME")
    endif()
    set(_rows "${_rows}| ${name} |${cells} ${verdict} |\n" PARENT_SCOPE)
endfunction()

_mg_case("")
foreach(_c IN LISTS _cases)
    _mg_case("${_c}")
endforeach()

# Check and print modes: --check accepts a current page, the print modes write it, and a one-byte edited owner review
# is reported stale. The owner-review print mode encodes for the
# console as the retired Python tool did (on Windows the title's en dash becomes one code-page byte) and ends with one
# more newline, so it is compared from its second line on, trailing newlines aside (SKIP_TITLE).
set(_mode_rows "")
function(_mg_mode name want_rc want_stdout_file)
    cmake_parse_arguments(PARSE_ARGV 3 A "SKIP_TITLE" "" "CPP;ENV")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env ${A_ENV} "${MG_LEDGER}" ${A_CPP}
        WORKING_DIRECTORY "${REPO}" RESULT_VARIABLE rc OUTPUT_VARIABLE oc ERROR_VARIABLE ec TIMEOUT 600)
    string(REPLACE "\r\n" "\n" oc "${oc}")
    set(verdict OK)
    if(NOT rc STREQUAL want_rc)
        set(verdict "FAILED exit ${rc}, expected ${want_rc}: ${ec}")
    elseif(NOT want_stdout_file STREQUAL "")
        file(READ "${want_stdout_file}" page)
        string(REPLACE "\r\n" "\n" page "${page}")
        if(A_SKIP_TITLE)
            foreach(v oc page)
                string(FIND "${${v}}" "\n" i)
                math(EXPR i "${i} + 1")
                string(SUBSTRING "${${v}}" ${i} -1 ${v})
                string(REGEX REPLACE "\n+$" "" ${v} "${${v}}")
            endforeach()
        endif()
        if(NOT oc STREQUAL page)
            set(verdict "FAILED stdout differs from ${want_stdout_file}")
        endif()
    endif()
    if(NOT verdict STREQUAL "OK")
        message(STATUS "MODE ${name}: ${verdict}")
        set(_failures ${_failures} ${name} PARENT_SCOPE)
    else()
        message(STATUS "MODE ${name}: OK (exit ${rc})")
    endif()
    set(_mode_rows "${_mode_rows}| ${name} | ${rc} | ${verdict} |\n" PARENT_SCOPE)
endfunction()

# The modes run on the pages the "real" case wrote (the pinned ledger, the same page root), so they check the check and
# print behaviour without depending on whether the committed pages are current (governance.owner_review and the gate
# check those).
set(_real "${SCRATCH}/real/cpp")
set(_ev_page "${_real}/feature-evidence.md")
set(_or_page "${_real}/owner-review.md")
set(_menv "MG_LEDGER_PATH=${_real}/.autonomy/ledger.json")
_mg_mode(evidence_check 0 "" CPP --root "${_page_root}" evidence --check --out "${_ev_page}" ENV "${_menv}")
_mg_mode(evidence_stdout 0 "${_ev_page}" CPP --root "${_page_root}" evidence --stdout ENV "${_menv}")
_mg_mode(owner_review_check 0 "" CPP --root "${_page_root}" owner-review --check --out "${_or_page}" ENV "${_menv}")
_mg_mode(owner_review_print 0 "${_or_page}" SKIP_TITLE CPP --root "${_page_root}" owner-review ENV "${_menv}")
# one byte edited: a copy of the page with its title changed
set(_edit_page "${SCRATCH}/modes/edited-owner-review.md")
file(READ "${_or_page}" _page)
string(REGEX REPLACE "^# " "#!" _page "${_page}")
file(WRITE "${_edit_page}" "${_page}")
_mg_mode(owner_review_check_edited 1 "" CPP --root "${_page_root}" owner-review --check --out "${_edit_page}"
    ENV "${_menv}")

list(LENGTH _failures _nf)
if(DEFINED REPORT AND NOT REPORT STREQUAL "")
    file(WRITE "${REPORT}" "## Fixture run: generated ledger pages (MG-839, MG-870)\n\nmg_ledger against the fixtures in "
        "`${EXPECTED}/reports`; files compared by SHA-256 (first 16 hex digits shown). Revision `${HEAD}`.\n\n"
        "| Case | feature-evidence.md | owner-review.md | baseline.md | reconciliation.json | Verdict |\n"
        "|---|---|---|---|---|---|\n${_rows}\n"
        "| Mode | mg_ledger exit | Verdict |\n|---|---|---|\n${_mode_rows}\n")
endif()
if(NOT _nf EQUAL 0)
    message(FATAL_ERROR "reports_diff.cmake: ${_nf} case(s) differ: ${_failures}")
endif()
if(RECORD)
    message(STATUS "reports_diff.cmake: ${_ncases} fixtures recorded")
else()
    message(STATUS "reports_diff.cmake: all cases SAME")
endif()
