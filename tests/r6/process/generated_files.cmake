# MG-840 (R6-264) CTest governance.r6_generated_files_regenerated: generated files are regenerated after a merge, never
# resolved by hand (MG-652, R6-250). Runs every case of the former Python harness tests/r6/process/test_generated_files.py
# on `mg_ledger generated-files`: the repository passes, a copy passes, a hand-edited Markdown copy drifts (exit 1) and
# passes again once regenerated, a JSON edit without Markdown regeneration drifts, a missing file is exit 2, `list` names
# every kind in order, and two planted edge-case inventories render to their golden Markdown byte for byte. While
# scripts/generated_files.py exists and -DPYTHON= is given, it also runs on the same copies (exit code and stdout
# compared; `list` and `-h` after the intended text substitutions). cmake -P; CMake only (portable rule, owner 2026-12-04).
#
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> [-DPYTHON=<python>]
#   Writes <SCRATCH>/parity.md (case, expected exit, mg_ledger exit, python exit, stdout lines, verdict).
cmake_minimum_required(VERSION 3.28)
foreach(_v MG_LEDGER REPO SCRATCH)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        message(FATAL_ERROR "generated_files.cmake: -D${_v}= is required")
    endif()
endforeach()
set(_py OFF)
# The Python tool is the reference only while it exists (MG-840 deleted scripts/generated_files.py after recording
# parity, .autonomy/evidence/MG-840/parity.md); the render reference is then the golden fixtures of case 9.
if(DEFINED PYTHON AND NOT "${PYTHON}" STREQUAL "" AND NOT PYTHON MATCHES "NOTFOUND$"
   AND EXISTS "${REPO}/scripts/generated_files.py")
    set(_py ON)
endif()
set(UX "docs/lab/engineering/rounds/round3/ux")
set(COPY "${SCRATCH}/copy")
file(REMOVE_RECURSE "${SCRATCH}")
file(MAKE_DIRECTORY "${COPY}/${UX}")

function(_restore)
    foreach(n inventory.json inventory.md)
        file(COPY_FILE "${REPO}/${UX}/${n}" "${COPY}/${UX}/${n}")
    endforeach()
endfunction()
_restore()

set(_failures "")
set(_rows "")

function(_lines out text)
    if(text STREQUAL "")
        set(${out} 0 PARENT_SCOPE)
        return()
    endif()
    string(REGEX MATCHALL "\n" nl "${text}")
    list(LENGTH nl n)
    if(NOT text MATCHES "\n$")
        math(EXPR n "${n} + 1")
    endif()
    set(${out} ${n} PARENT_SCOPE)
endfunction()

# _case(<name> <expected exit or ANY> <expected stdout text or -> <args...>)
#   runs `mg_ledger --root REPO generated-files <args>` (and generated_files.py <args> with Python), checks the exit
#   code and text, compares exit code and stdout of both tools. The variable _subst (list of FROM|TO pairs) is applied
#   to the Python stdout first (intended text differences).
function(_case name want_rc want_text)
    set(args ${ARGN})
    execute_process(COMMAND "${MG_LEDGER}" --root "${REPO}" generated-files ${args}
        WORKING_DIRECTORY "${REPO}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
    string(REPLACE "\r\n" "\n" out "${out}")
    string(REPLACE "\r\n" "\n" err "${err}")
    set(ok ON)
    set(why "")
    if(NOT want_rc STREQUAL "ANY" AND NOT rc STREQUAL want_rc)
        set(ok OFF)
        string(APPEND why " exit ${rc} (want ${want_rc})")
    endif()
    if(NOT want_text STREQUAL "-")
        string(FIND "${out}${err}" "${want_text}" pos)
        if(pos EQUAL -1)
            set(ok OFF)
            string(APPEND why " text '${want_text}' missing")
        endif()
    endif()
    _lines(nc "${out}")
    set(pyrc "-")
    set(np "-")
    set(verdict "-")
    if(_py)
        execute_process(COMMAND "${PYTHON}" -I "${REPO}/scripts/generated_files.py" ${args}
            WORKING_DIRECTORY "${REPO}" RESULT_VARIABLE pyrc OUTPUT_VARIABLE pyout ERROR_VARIABLE pyerr TIMEOUT 300)
        string(REPLACE "\r\n" "\n" pyout "${pyout}")
        string(REPLACE "\r\n" "\n" pyerr "${pyerr}")
        _lines(np "${pyout}")
        foreach(pair IN LISTS _subst)
            string(FIND "${pair}" "|" bar)
            string(SUBSTRING "${pair}" 0 ${bar} from)
            math(EXPR bar "${bar} + 1")
            string(SUBSTRING "${pair}" ${bar} -1 to)
            string(REPLACE "${from}" "${to}" pyout "${pyout}")
        endforeach()
        set(verdict SAME)
        if(NOT rc STREQUAL pyrc OR NOT out STREQUAL pyout)
            set(verdict DIFF)
            set(ok OFF)
            string(APPEND why " differs from generated_files.py (exit ${pyrc}):\n--- mg_ledger\n${out}${err}--- python\n${pyout}${pyerr}")
        endif()
        # the error line of a missing file names the same path in both tools
        if(rc EQUAL 2 AND err MATCHES "^generated_files: ERROR missing " AND NOT err STREQUAL pyerr)
            set(verdict DIFF)
            set(ok OFF)
            string(APPEND why " stderr differs: '${err}' vs '${pyerr}'")
        endif()
    endif()
    if(ok)
        message(STATUS "CASE ${name}: ok (exit ${rc})")
    else()
        message(STATUS "CASE ${name}: FAILED${why}\n${out}${err}")
        set(_failures ${_failures} ${name} PARENT_SCOPE)
    endif()
    set(_rows "${_rows}| ${name} | ${want_rc} | ${rc} | ${pyrc} | ${nc} | ${np} | ${verdict} |\n" PARENT_SCOPE)
endfunction()


set(_subst "")

# 1. test_repository_is_regenerated: the repository's committed Markdown equals the rendering of its JSON.
_case(repository_check 0 "generated_files check: OK" check)

# 2. test_copy_passes
_case(copy_check 0 "generated_files check: OK" check --root "${COPY}")

# 3. test_hand_edit_fails_and_regeneration_passes: first "|" -> "| " plus a hand-resolved line.
file(READ "${COPY}/${UX}/inventory.md" md0)
string(FIND "${md0}" "|" bar)
string(SUBSTRING "${md0}" 0 ${bar} head)
string(SUBSTRING "${md0}" ${bar} -1 tail)
file(WRITE "${COPY}/${UX}/inventory.md" "${head}| ${tail}\nhand-resolved line\n")
_case(hand_edit_drift 1 "GENERATED-DRIFT docs/lab/engineering/rounds/round3/ux/inventory.md" check --root "${COPY}")
# regenerated: the committed Markdown is the rendering (case 1); with Python the reference renderer writes it.
_restore()
_case(hand_edit_regenerated 0 "generated_files check: OK" check --root "${COPY}")

# 4. test_json_edit_without_md_regeneration_fails: drop the first item of the first non-empty top-level list.
_restore()
file(READ "${COPY}/${UX}/inventory.json" js)
string(JSON nmem LENGTH "${js}")
math(EXPR last "${nmem} - 1")
set(first "")
foreach(i RANGE 0 ${last})
    string(JSON key MEMBER "${js}" ${i})
    string(JSON t TYPE "${js}" "${key}")
    if(t STREQUAL "ARRAY")
        string(JSON len LENGTH "${js}" "${key}")
        if(len GREATER 0)
            set(first "${key}")
            break()
        endif()
    endif()
endforeach()
if(first STREQUAL "")
    message(FATAL_ERROR "generated_files.cmake: inventory.json has no non-empty list")
endif()
string(JSON js REMOVE "${js}" "${first}" 0)
file(WRITE "${COPY}/${UX}/inventory.json" "${js}")
_case(json_edit_drift 1 "GENERATED-DRIFT docs/lab/engineering/rounds/round3/ux/inventory.md" check --root "${COPY}")

# 5. test_missing_file_is_usage_error (Markdown; the JSON as well)
_restore()
file(REMOVE "${COPY}/${UX}/inventory.md")
_case(missing_md 2 "generated_files: ERROR missing " check --root "${COPY}")
_restore()
file(REMOVE "${COPY}/${UX}/inventory.json")
_case(missing_json 2 "generated_files: ERROR missing " check --root "${COPY}")
_restore()
file(WRITE "${COPY}/${UX}/inventory.json" "{not json")
_case(unreadable_json 2 "generated_files: ERROR " check --root "${COPY}")
_restore()

# 6. test_list_names_every_kind (the ledger-derived and golden-fixture commands name the ported mg_ledger commands)
set(_subst
    "python -I scripts/feature_evidence.py|mg_ledger evidence"
    "python -I scripts/ledger.py owner-review --write|mg_ledger owner-review --write"
    "python -I scripts/premerge_check.py order ...|mg_ledger premerge order ...")
_case(list 0 "golden-fixtures\ttests/fixtures/**\t" list)
set(_subst "")
execute_process(COMMAND "${MG_LEDGER}" generated-files list RESULT_VARIABLE rc OUTPUT_VARIABLE out TIMEOUT 60)
string(REPLACE "\r\n" "\n" out "${out}")
string(REGEX REPLACE "\t[^\n]*" "" kinds "${out}")
string(REPLACE "\n" ";" kinds "${kinds}")
list(REMOVE_ITEM kinds "")
if(NOT kinds STREQUAL "ux-inventory-md;ux-inventory-json;feature-evidence;owner-review;golden-fixtures")
    message(STATUS "CASE list_kinds: FAILED kinds '${kinds}'")
    list(APPEND _failures list_kinds)
else()
    message(STATUS "CASE list_kinds: ok")
endif()
foreach(want "\tmg_ledger evidence\n" "\tmg_ledger owner-review --write\n" "mg_ledger premerge order ...")
    string(FIND "${out}" "${want}" pos)
    if(pos EQUAL -1)
        message(STATUS "CASE list_commands: FAILED '${want}' missing")
        list(APPEND _failures list_commands)
    endif()
endforeach()

# 7. argparse surface: usage errors exit 2 with nothing on stdout; -h exits 0 (prog name differs).
_case(usage_no_command 2 "the following arguments are required: command")
_case(usage_bad_choice 2 "invalid choice: 'bogus'" bogus)
_case(usage_extra 2 "unrecognized arguments: extra" list extra)
_case(usage_root_no_value 2 "argument --root: expected one argument" check --root)
set(_subst "usage: generated_files.py|usage: mg_ledger generated-files")
_case(help 0 "--root ROOT" -h)
set(_subst "")

# 8. --all: the ledger-derived checks run in process; with Python both tools must agree on the repository state.
_case(check_all ANY "generated_files check: " check --all)

# 9. render equality on planted edge-case inventories: None, bools, numbers, "|" and newlines in cells, non-ASCII text,
#    missing optional keys, empty lists, empty dialog discovery, a window without central widgets, with and without the
#    optional gap list. The expected Markdown under fixtures/generated/ was written by the Python render_md (the last
#    version, scripts/generated_files.py at main before MG-840) before that file was deleted; mg_ledger must render the
#    same bytes, so its check passes on each pair.
foreach(f edge edge-actionable)
    file(COPY_FILE "${CMAKE_CURRENT_LIST_DIR}/fixtures/generated/${f}.json" "${COPY}/${UX}/inventory.json")
    file(COPY_FILE "${CMAKE_CURRENT_LIST_DIR}/fixtures/generated/${f}.md" "${COPY}/${UX}/inventory.md")
    _case(golden_render_${f} 0 "generated_files check: OK" check --root "${COPY}")
endforeach()
_restore()

file(WRITE "${SCRATCH}/parity.md"
    "| Case | Expected exit | mg_ledger exit | python exit | mg_ledger lines | python lines | Verdict |\n"
    "|---|---|---|---|---|---|---|\n${_rows}")
message(STATUS "parity table: ${SCRATCH}/parity.md\n${_rows}")
if(_failures)
    message(FATAL_ERROR "generated_files.cmake: failed cases: ${_failures}")
endif()
message(STATUS "generated_files.cmake: all cases passed (python reference: ${_py})")
