# Fixed expected-output test for the generated ledger pages (MG-839, R6-263; MG-870; CTest
# governance.r6_ledger_cpp_evidence_diff). For the pinned ledger and every planted variant (cases/reports/*.cmake, same
# convention as ledger_cases.cmake: edit `doc`), mg_ledger writes on a scratch copy
#   feature-evidence.md                 mg_ledger evidence --out
#   owner-review.md                     mg_ledger owner-review --write --out
#   baseline.md + reconciliation.json   mg_ledger baseline report --root <copy>
# and the exit codes and the SHA-256 of the four files are compared with the case's fixture under
# EXPECTED/reports/<case>.txt. With LEDGER_REV the cases run on the tree of that commit (git archive), not the
# working tree. The fixtures were recorded on the pinned commit right after a differential run in which
# the retired Python generators wrote the same four files for every case (parity record:
# specs/870-mg-870-retire-ledger-py-and-feature-evidence-py/parity.md; the page headers then changed from the Python
# command names to `mg_ledger evidence` / `mg_ledger owner-review --write`, the only recorded difference). On the real
# tree the check and print modes are checked against the committed pages. cmake -P; CMake only (portable rule).
#
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> -DEXPECTED=<fixture root> [-DLEDGER_REV=<rev>]
#   [-DCASES=<a.cmake|b.cmake...>] [-DREPORT=<md>] [-DRECORD=ON]
cmake_minimum_required(VERSION 3.28)
foreach(_v MG_LEDGER REPO SCRATCH EXPECTED)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        message(FATAL_ERROR "reports_diff.cmake: -D${_v}= is required")
    endif()
endforeach()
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
    # The pages also depend on the tree (spec directories, test sources, evidence paths): the cases read the tree of the
    # pinned commit too, so a later merge (a new specs/ directory) cannot change their fixtures. Local evidence under
    # .autonomy/evidence is never read for the pages (shown as "(local)"), so CI and local runs agree.
    set(_case_root "${SCRATCH}/tree")
    file(MAKE_DIRECTORY "${_case_root}")
    execute_process(COMMAND git -C "${REPO}" archive -o "${SCRATCH}/tree.tar" "${LEDGER_REV}"
        RESULT_VARIABLE _rc ERROR_VARIABLE _err TIMEOUT 300)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "reports_diff.cmake: the tree at ${LEDGER_REV} is not readable: ${_err}")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E tar xf "${SCRATCH}/tree.tar" WORKING_DIRECTORY "${_case_root}"
        RESULT_VARIABLE _rc ERROR_VARIABLE _err TIMEOUT 300)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "reports_diff.cmake: extracting the tree at ${LEDGER_REV} failed: ${_err}")
    endif()
    file(REMOVE "${SCRATCH}/tree.tar")
else()
    set(_case_root "${REPO}")
    file(READ "${REPO}/.autonomy/ledger.json" _base_doc)
endif()
execute_process(COMMAND git -C "${REPO}" rev-parse HEAD OUTPUT_VARIABLE HEAD OUTPUT_STRIP_TRAILING_WHITESPACE TIMEOUT 60)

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
            "${MG_LEDGER}" --root "${_case_root}" evidence --out "${cpp}/feature-evidence.md"
        WORKING_DIRECTORY "${_case_root}" RESULT_VARIABLE rc1 OUTPUT_VARIABLE o1 ERROR_VARIABLE e1 TIMEOUT 600)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env "MG_LEDGER_PATH=${cpp}/.autonomy/ledger.json"
            "${MG_LEDGER}" --root "${_case_root}" owner-review --write --out "${cpp}/owner-review.md"
        WORKING_DIRECTORY "${_case_root}" RESULT_VARIABLE rc2 OUTPUT_VARIABLE o2 ERROR_VARIABLE e2 TIMEOUT 600)
    execute_process(COMMAND "${MG_LEDGER}" --root "${_case_root}" baseline report --root "${cpp}"
        WORKING_DIRECTORY "${_case_root}" RESULT_VARIABLE rc3 OUTPUT_VARIABLE o3 ERROR_VARIABLE e3 TIMEOUT 600)
    set(fp "exit evidence ${rc1}, owner-review ${rc2}, baseline report ${rc3}\n")
    set(cells "")
    foreach(f feature-evidence.md owner-review.md docs/lab/engineering/rounds/round2/baseline.md
              .autonomy/baseline/reconciliation.json)
        _mg_hash("${cpp}/${f}" h)
        string(APPEND fp "file ${f}: sha256 ${h}\n")
        string(SUBSTRING "${h}" 0 16 h16)
        set(cells "${cells} `${h16}` |")
    endforeach()
    set(problems "")
    set(fixture "${EXPECTED}/reports/${name}.txt")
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

# Check and print modes on the real tree (read-only): the committed pages are current, the print modes write them, and
# a one-byte edited owner review in a scratch root is reported stale. The owner-review print mode encodes for the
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

set(_ev_page "${REPO}/docs/lab/engineering/reports/feature-evidence.md")
set(_or_page "${REPO}/docs/lab/engineering/rounds/round2/owner-review.md")
_mg_mode(evidence_check 0 "" CPP --root "${REPO}" evidence --check)
_mg_mode(evidence_stdout 0 "${_ev_page}" CPP --root "${REPO}" evidence --stdout)
_mg_mode(owner_review_check 0 "" CPP --root "${REPO}" owner-review --check)
_mg_mode(owner_review_print 0 "${_or_page}" SKIP_TITLE CPP --root "${REPO}" owner-review)
# one byte edited: the page under a scratch root
set(_edit_root "${SCRATCH}/modes/edited")
set(_edit_page "${_edit_root}/docs/lab/engineering/rounds/round2/owner-review.md")
file(MAKE_DIRECTORY "${_edit_root}/docs/lab/engineering/rounds/round2")
file(WRITE "${_edit_root}/.git" "")
file(READ "${_or_page}" _page)
string(REPLACE "\r\n" "\n" _page "${_page}")
string(REGEX REPLACE "^# " "#!" _page "${_page}")
file(WRITE "${_edit_page}" "${_page}")
_mg_mode(owner_review_check_edited 1 "" CPP --root "${_edit_root}" owner-review --check
    ENV "MG_LEDGER_PATH=${REPO}/.autonomy/ledger.json")

list(LENGTH _failures _nf)
if(DEFINED REPORT AND NOT REPORT STREQUAL "")
    file(WRITE "${REPORT}" "## Fixture run: generated ledger pages (MG-839, MG-870)\n\nmg_ledger against the fixtures in "
        "`${EXPECTED}/reports`; files compared by SHA-256 (first 16 hex digits shown). Revision `${HEAD}`.\n\n"
        "| Case | feature-evidence.md | owner-review.md | baseline.md | reconciliation.json | Verdict |\n"
        "|---|---|---|---|---|---|\n${_rows}\n"
        "| Mode (real tree) | mg_ledger exit | Verdict |\n|---|---|---|\n${_mode_rows}\n")
endif()
if(NOT _nf EQUAL 0)
    message(FATAL_ERROR "reports_diff.cmake: ${_nf} case(s) differ: ${_failures}")
endif()
if(RECORD)
    message(STATUS "reports_diff.cmake: ${_ncases} fixtures recorded")
else()
    message(STATUS "reports_diff.cmake: all cases SAME")
endif()
