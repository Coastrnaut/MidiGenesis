# MG-840 (R6-264) CTest governance.r6_generated_files_regenerated: generated files are regenerated after a merge, never
# resolved by hand (MG-652, R6-250). Runs every case of the former Python harness tests/r6/process/test_generated_files.py
# on `mg_ledger generated-files`: the repository passes, a copy passes, a hand-edited Markdown copy drifts (exit 1) and
# passes again once regenerated, a JSON edit without Markdown regeneration drifts, a missing file is exit 2, `list` names
# every kind in order. With -DPYTHON= also: scripts/generated_files.py runs on the same copies (exit code and stdout
# compared; `list` and `-h` after the intended text substitutions) and ux_inventory.render_md renders the committed, the
# edited and a planted edge-case inventory, which mg_ledger must accept byte for byte (its check compares the Markdown
# with its own rendering). cmake -P; CMake only (portable rule, owner 2026-12-04).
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
if(DEFINED PYTHON AND NOT "${PYTHON}" STREQUAL "" AND NOT PYTHON MATCHES "NOTFOUND$")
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

# Python reference rendering: ux_inventory.render_md(json) written to <md> with "\n" line ends.
set(_render_py "import sys, json; sys.path.insert(0, sys.argv[1]); import ux_inventory as U; open(sys.argv[3], 'w', encoding='utf-8', newline='\\n').write(U.render_md(json.loads(open(sys.argv[2], encoding='utf-8').read())))")
function(_py_render json md)
    execute_process(COMMAND "${PYTHON}" -I -c "${_render_py}" "${REPO}/scripts" "${json}" "${md}"
        RESULT_VARIABLE rc ERROR_VARIABLE err TIMEOUT 120)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "generated_files.cmake: ux_inventory.render_md failed (${rc}): ${err}")
    endif()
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
if(_py)
    _py_render("${COPY}/${UX}/inventory.json" "${COPY}/${UX}/inventory.md")
endif()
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
if(_py)
    # render equality on the edited inventory: Python's rendering must be what mg_ledger renders
    _py_render("${COPY}/${UX}/inventory.json" "${COPY}/${UX}/inventory.md")
    _case(json_edit_python_rendering 0 "generated_files check: OK" check --root "${COPY}")
endif()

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

# 9. render equality on a planted edge-case inventory (Python only): None, bools, numbers, "|" and newlines in cells,
#    non-ASCII text, missing optional keys, empty lists, empty dialog discovery, a window without central widgets.
if(_py)
    set(edge [=[{
  "platform": "edge é",
  "dialog_discovery": "",
  "window": {},
  "menus": [{"id": "menu:F", "title": "F|le", "mnemonic": "F"}, {"id": "menu:X", "title": "X", "mnemonic": ""},
            {"id": "menu:V/Panels", "title": "V/Panels", "mnemonic": 7}],
  "actions": [
    {"id": "action:a", "menu": "menu:F", "text": "Open | close\nnext", "mnemonic": null, "shortcut": "Ctrl+O, Ctrl+P",
     "checkable": 1, "shows_dock": "dock:d1", "status_tip": 1.5},
    {"id": "action:b", "menu": "menu:Édit → x", "text": true, "mnemonic": "E", "shortcut": "",
     "checkable": false, "shows_dock": "", "status_tip": 1e16}],
  "docks": [
    {"id": "dock:d1", "title": "D|1", "area": "left", "tab_group": ["dock:d2", "dock:é"], "visible": true,
     "raised": 0, "panel_type": "mg::gui::Panel", "menu_action": "action:a", "controls": ["c1", "c2"]},
    {"id": "dock:d2", "title": null, "area": 3, "tab_group": [], "visible": null, "raised": "yes", "panel_type": "",
     "menu_action": "", "controls": []}],
  "dialogs": [
    {"id": "dialog:Q", "kind": "source-scan", "modal": true, "entries": ["action:a", "x|y"], "files": [], "controls": []},
    {"id": "dialog:R", "kind": "live", "modal": false, "entries": [], "files": ["src/gui/a.cpp", "src/gui/b.cpp"],
     "controls": ["c3"]}],
  "shortcuts": [{"sequence": "Ctrl+O", "ids": ["action:a"]}, {"sequence": "A|B", "ids": ["action:a", "shortcut:x/A"]}],
  "gaps": {
    "docks_without_menu_action": ["dock:d2"], "actions_without_shortcut": [], "modal_dialog_sites": ["dialog:Q"],
    "duplicate_shortcuts": [{"sequence": "Ctrl+O", "ids": ["action:a", "action:b"]}],
    "duplicate_mnemonics": [],
    "local_shortcuts_shadowing_menu_mnemonics": [{"sequence": "Alt+F", "id": "shortcut:x/Alt+F", "menu": "menu:F"}],
    "controls_without_accessible_name": ["control:central/a"], "controls_without_object_name": []},
  "controls": [
    {"id": "control:central/a", "owner": "central", "type": "QPushButton", "text": null, "accessible_name": null},
    {"id": "control:d/b", "owner": "dock:d1", "type": "Qt::QSlider", "text": "t|x\ny", "accessible_name": "",
     "has_object_name": true, "hidden": 0},
    {"id": "control:central/c", "owner": "central", "accessible_name": "Named ü", "has_object_name": 1,
     "hidden": true},
    {"id": "control:dialog/d", "owner": "dialog:R", "type": "a::b::C", "text": "Tab A, Tab B"}],
  "counts": {"menus": 3, "actions": 2, "docks": 2, "controls": 4, "dialogs": 2}
}
]=])
    file(WRITE "${COPY}/${UX}/inventory.json" "${edge}")
    _py_render("${COPY}/${UX}/inventory.json" "${COPY}/${UX}/inventory.md")
    _case(edge_inventory_python_rendering 0 "generated_files check: OK" check --root "${COPY}")
    # the same inventory with the optional gap list present
    string(REPLACE [["controls_without_object_name": []}]] [["controls_without_object_name": [], "controls_without_actionable_name": ["control:d/b"]}]] edge "${edge}")
    file(WRITE "${COPY}/${UX}/inventory.json" "${edge}")
    _py_render("${COPY}/${UX}/inventory.json" "${COPY}/${UX}/inventory.md")
    _case(edge_inventory_actionable_python_rendering 0 "generated_files check: OK" check --root "${COPY}")
    # and the committed inventory rendered by Python equals the committed Markdown byte for byte (LF)
    _py_render("${REPO}/${UX}/inventory.json" "${SCRATCH}/python-render.md")
    file(READ "${SCRATCH}/python-render.md" a)
    file(READ "${REPO}/${UX}/inventory.md" b)
    string(REPLACE "\r\n" "\n" b "${b}")
    if(NOT a STREQUAL b)
        message(STATUS "CASE committed_python_rendering: FAILED (the committed Markdown is not render_md of the JSON)")
        list(APPEND _failures committed_python_rendering)
    else()
        message(STATUS "CASE committed_python_rendering: ok")
    endif()
    _restore()
endif()

file(WRITE "${SCRATCH}/parity.md"
    "| Case | Expected exit | mg_ledger exit | python exit | mg_ledger lines | python lines | Verdict |\n"
    "|---|---|---|---|---|---|---|\n${_rows}")
message(STATUS "parity table: ${SCRATCH}/parity.md\n${_rows}")
if(_failures)
    message(FATAL_ERROR "generated_files.cmake: failed cases: ${_failures}")
endif()
message(STATUS "generated_files.cmake: all cases passed (python reference: ${_py})")
