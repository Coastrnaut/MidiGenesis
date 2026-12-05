# Differential test for the generated ledger pages (MG-839, R6-263; CTest governance.r6_ledger_cpp_evidence_diff).
# For the real ledger and every planted variant (cases/reports/*.cmake, same convention as ledger_diff.cmake: edit
# `doc`), the Python generators and mg_ledger each write, on their own scratch copy:
#   feature-evidence.md   python: feature_evidence.render(d)       mg_ledger evidence --out
#   owner-review.md       python: ledger.render_owner_review(d)    mg_ledger owner-review --write --out
#   baseline.md + reconciliation.json   baseline_check.py report --root <copy>   mg_ledger baseline report --root <copy>
# The Python pages are written with the generators' own write call (write_text(text, encoding="utf-8",
# newline="\n")); the generators themselves only write the real pages, which this test never touches. The four files
# are compared by SHA-256. On the real tree the check and print modes are compared too (exit code and output).
# cmake -P; CMake only (portable rule, owner 2026-12-04).
#
#   -DMG_LEDGER=<exe> -DPYTHON=<python> -DREPO=<repo> -DSCRATCH=<dir> [-DCASES=<a.cmake|b.cmake...>] [-DREPORT=<md>]
cmake_minimum_required(VERSION 3.28)
foreach(_v MG_LEDGER PYTHON REPO SCRATCH)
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
file(READ "${REPO}/.autonomy/ledger.json" _base_doc)
execute_process(COMMAND git -C "${REPO}" rev-parse HEAD OUTPUT_VARIABLE HEAD OUTPUT_STRIP_TRAILING_WHITESPACE TIMEOUT 60)

set(_py_render [=[
import json, pathlib, sys
repo, led, ev_out, or_out = sys.argv[1:5]
sys.path.insert(0, str(pathlib.Path(repo) / "scripts"))
import feature_evidence, ledger
d = json.loads(pathlib.Path(led).read_text(encoding="utf-8"))
for out, text in ((ev_out, feature_evidence.render(d)), (or_out, ledger.render_owner_review(d))):
    pathlib.Path(out).write_text(text, encoding="utf-8", newline="\n")
]=])

set(_rows "")
set(_failures "")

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
    set(CASE_DIR "${SCRATCH}/${name}")
    set(doc "${_base_doc}")
    if(NOT case_file STREQUAL "")
        include("${case_file}")
    endif()
    set(problems "")
    foreach(side py cpp)
        file(MAKE_DIRECTORY "${CASE_DIR}/${side}/.autonomy/baseline")
        file(WRITE "${CASE_DIR}/${side}/.autonomy/ledger.json" "${doc}")
    endforeach()
    set(py "${CASE_DIR}/py")
    set(cpp "${CASE_DIR}/cpp")
    execute_process(COMMAND "${PYTHON}" -I -c "${_py_render}" "${REPO}" "${py}/.autonomy/ledger.json"
            "${py}/feature-evidence.md" "${py}/owner-review.md"
        WORKING_DIRECTORY "${REPO}" RESULT_VARIABLE rc_py1 OUTPUT_VARIABLE o ERROR_VARIABLE e1 TIMEOUT 600)
    execute_process(COMMAND "${PYTHON}" -I "${REPO}/scripts/baseline_check.py" report --root "${py}"
        WORKING_DIRECTORY "${REPO}" RESULT_VARIABLE rc_py2 OUTPUT_VARIABLE o2 ERROR_VARIABLE e2 TIMEOUT 600)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env "MG_LEDGER_PATH=${cpp}/.autonomy/ledger.json"
            "${MG_LEDGER}" --root "${REPO}" evidence --out "${cpp}/feature-evidence.md"
        WORKING_DIRECTORY "${REPO}" RESULT_VARIABLE rc_c1 OUTPUT_VARIABLE o3 ERROR_VARIABLE e3 TIMEOUT 600)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env "MG_LEDGER_PATH=${cpp}/.autonomy/ledger.json"
            "${MG_LEDGER}" --root "${REPO}" owner-review --write --out "${cpp}/owner-review.md"
        WORKING_DIRECTORY "${REPO}" RESULT_VARIABLE rc_c2 OUTPUT_VARIABLE o4 ERROR_VARIABLE e4 TIMEOUT 600)
    execute_process(COMMAND "${MG_LEDGER}" --root "${REPO}" baseline report --root "${cpp}"
        WORKING_DIRECTORY "${REPO}" RESULT_VARIABLE rc_c3 OUTPUT_VARIABLE o5 ERROR_VARIABLE e5 TIMEOUT 600)
    foreach(pair "py_render;${rc_py1};${e1}" "py_baseline;${rc_py2};${e2}" "cpp_evidence;${rc_c1};${e3}"
                 "cpp_owner_review;${rc_c2};${e4}" "cpp_baseline;${rc_c3};${e5}")
        list(GET pair 0 what)
        list(GET pair 1 rc)
        if(NOT rc STREQUAL "0")
            list(GET pair 2 err)
            string(REGEX REPLACE "\n.*" "" err "${err}")
            list(APPEND problems "${what} exit ${rc}: ${err}")
        endif()
    endforeach()
    set(cells "")
    foreach(f feature-evidence.md owner-review.md docs/lab/engineering/rounds/round2/baseline.md
              .autonomy/baseline/reconciliation.json)
        _mg_hash("${py}/${f}" hp)
        _mg_hash("${cpp}/${f}" hc)
        get_filename_component(short "${f}" NAME)
        if(NOT hp STREQUAL hc OR hp STREQUAL "missing")
            list(APPEND problems "${short} differs (py ${hp}, cpp ${hc})")
            set(cells "${cells} ${short} DIFFERENT |")
        else()
            string(SUBSTRING "${hp}" 0 16 h16)
            set(cells "${cells} `${h16}` |")
        endif()
    endforeach()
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

# Check and print modes on the real tree (read-only) and a one-byte edited owner review in a scratch root.
set(_mode_rows "")
function(_mg_mode name)
    cmake_parse_arguments(PARSE_ARGV 1 A "" "" "PY;CPP;ENV")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env ${A_ENV} "${PYTHON}" -I ${A_PY}
        WORKING_DIRECTORY "${REPO}" RESULT_VARIABLE rp OUTPUT_VARIABLE op ERROR_VARIABLE ep TIMEOUT 600)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env ${A_ENV} "${MG_LEDGER}" ${A_CPP}
        WORKING_DIRECTORY "${REPO}" RESULT_VARIABLE rc OUTPUT_VARIABLE oc ERROR_VARIABLE ec TIMEOUT 600)
    string(REPLACE "\r\n" "\n" op "${op}")
    string(REPLACE "\r\n" "\n" oc "${oc}")
    # Python tracebacks and the C++ reason differ on stderr; when both exit 1 with an exception only the empty
    # stdout is compared.
    set(sp "${ep}")
    set(sc "${ec}")
    if(sp MATCHES "Traceback" AND rp STREQUAL "1")
        set(sp "<exception>")
        set(sc "<exception>")
    endif()
    string(REPLACE "\r\n" "\n" sp "${sp}")
    string(REPLACE "\r\n" "\n" sc "${sc}")
    set(verdict SAME)
    if(NOT rp STREQUAL rc OR NOT op STREQUAL oc OR NOT sp STREQUAL sc)
        set(verdict DIFFERENT)
        string(SUBSTRING "${op}" 0 200 op200)
        string(SUBSTRING "${oc}" 0 200 oc200)
        message(STATUS "MODE ${name}: DIFFERENT exit py=${rp} cpp=${rc}; stdout py=[${op200}] cpp=[${oc200}]; stderr py=[${sp}] cpp=[${sc}]")
        set(_failures ${_failures} ${name} PARENT_SCOPE)
    else()
        message(STATUS "MODE ${name}: SAME (exit ${rp})")
    endif()
    string(LENGTH "${op}" lp)
    set(_mode_rows "${_mode_rows}| ${name} | ${rp} | ${rc} | ${lp} | ${verdict} |\n" PARENT_SCOPE)
endfunction()

file(MAKE_DIRECTORY "${SCRATCH}/modes")
file(WRITE "${SCRATCH}/modes/ledger.json" "${_base_doc}")
_mg_mode(evidence_check PY "${REPO}/scripts/feature_evidence.py" --check CPP --root "${REPO}" evidence --check)
_mg_mode(evidence_stdout PY "${REPO}/scripts/feature_evidence.py" --stdout CPP --root "${REPO}" evidence --stdout)
_mg_mode(owner_review_check PY "${REPO}/scripts/ledger.py" owner-review --check CPP --root "${REPO}" owner-review --check
    ENV "MG_LEDGER_PATH=${SCRATCH}/modes/ledger.json")
_mg_mode(owner_review_print PY "${REPO}/scripts/ledger.py" owner-review CPP --root "${REPO}" owner-review
    ENV "MG_LEDGER_PATH=${SCRATCH}/modes/ledger.json")
# one byte edited: the page under a scratch root; Python's paths are pointed there in-process
set(_edit_root "${SCRATCH}/modes/edited")
set(_edit_page "${_edit_root}/docs/lab/engineering/rounds/round2/owner-review.md")
file(MAKE_DIRECTORY "${_edit_root}/docs/lab/engineering/rounds/round2")
file(WRITE "${_edit_root}/.git" "")
file(READ "${REPO}/docs/lab/engineering/rounds/round2/owner-review.md" _page)
string(REPLACE "\r\n" "\n" _page "${_page}")
string(REGEX REPLACE "^# " "#!" _page "${_page}")
file(WRITE "${_edit_page}" "${_page}")
set(_py_check [=[
import argparse, pathlib, sys
repo, root = sys.argv[1:3]
sys.path.insert(0, str(pathlib.Path(repo) / "scripts"))
import ledger
ledger.ROOT = pathlib.Path(root)
ledger.OWNER_REVIEW = ledger.ROOT / "docs" / "lab" / "engineering" / "rounds" / "round2" / "owner-review.md"
sys.exit(ledger.cmd_owner_review(argparse.Namespace(write=False, check=True)))
]=])
_mg_mode(owner_review_check_edited PY -c "${_py_check}" "${REPO}" "${_edit_root}" CPP --root "${_edit_root}" owner-review --check
    ENV "MG_LEDGER_PATH=${SCRATCH}/modes/ledger.json")

list(LENGTH _failures _nf)
if(DEFINED REPORT AND NOT REPORT STREQUAL "")
    file(WRITE "${REPORT}" "## Differential run: generated ledger pages (MG-839)\n\nPython generators vs mg_ledger on "
        "separate scratch copies of the ledger; files compared by SHA-256 (first 16 hex digits shown). Revision `${HEAD}`.\n\n"
        "| Case | feature-evidence.md | owner-review.md | baseline.md | reconciliation.json | Verdict |\n"
        "|---|---|---|---|---|---|\n${_rows}\n"
        "| Mode (real tree) | Python exit | mg_ledger exit | stdout bytes | Verdict |\n|---|---|---|---|---|\n${_mode_rows}\n")
endif()
if(NOT _nf EQUAL 0)
    message(FATAL_ERROR "reports_diff.cmake: ${_nf} case(s) differ: ${_failures}")
endif()
message(STATUS "reports_diff.cmake: all cases SAME")
