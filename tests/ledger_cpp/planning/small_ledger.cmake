# ledger_cpp.no_lost_record (MG-3434): the cases of crash.cmake that lose work when they go wrong, on a ledger of three planted
# records instead of the 17 MB one, so that the gate can run them: a program that has the ledger or the plan open and changes it
# keeps its change (Windows only: elsewhere an open file can be replaced at once); a crash between the plan and the ledger is
# reported with the id and the repair, and the repair works; three programs that write at the same time, four times each, all
# land. The planted repository and the copies are under the build tree; the real repository is neither read nor written.
#   -DMG_LEDGER=<exe> -DSCRATCH=<dir> -DSTANDIN=<mg_start_failure_standin>
cmake_minimum_required(VERSION 3.28)
foreach(_v MG_LEDGER SCRATCH STANDIN)
    if("${${_v}}" STREQUAL "")
        message(FATAL_ERROR "small_ledger.cmake: -D${_v}= is required")
    endif()
endforeach()

# ---------------------------------------------------------------- the planted repository: three records and their plan
set(REPO "${SCRATCH}-repo")
file(REMOVE_RECURSE "${REPO}")
set(EM "—")  # the separator of a plan heading (U+2014)
set(_plan "### Phase ${EM} Backlog\n")
set(_records)
foreach(_n 001 002 003)
    string(APPEND _plan "\n#### MG-${_n} ${EM} Entry ${_n}\n\n**Dependency:** none. **Spec slug:** mg-${_n}-entry. "
                        "**Scope:** s. **Acceptance:** a.\n")
    list(APPEND _records "{\"id\": \"MG-${_n}\", \"name\": \"Entry ${_n}\", \"state\": \"pending\", \"predecessors\": [], \"scope\": \"s\", \"acceptance\": \"a\", \"spec_path\": null, \"real_validation\": {\"state\": \"not_applicable\"}, \"checks\": [], \"evidence\": [], \"notes\": [], \"started_utc\": \"2026-12-01T00:00:00+00:00\"}")
endforeach()
list(JOIN _records ", " _records)
file(WRITE "${REPO}/docs/lab/engineering/rounds/archive/autocreator-round1.md" "# round 1 (planted)\n")
file(WRITE "${REPO}/docs/lab/engineering/rounds/archive/autocreator-round2.md" "# round 2 (planted)\n")
file(WRITE "${REPO}/.autonomy/ledger.json"
    "{\"current\": \"MG-001\", \"features\": [${_records}], \"backlog\": {\"first_id\": \"MG-001\", \"count\": 3, \"plan\": \"plan.md\", \"note\": \"planted\"}}\n")

set(DRIVER small_ledger.cmake)
include("${CMAKE_CURRENT_LIST_DIR}/common.cmake")
set(L "${SCRATCH}/ledger.json")
set(P "${SCRATCH}/plan.md")
set(PE "MG_PLAN_PATH=${P}")
_lg_copy_live("${L}")
file(WRITE "${P}" "${_plan}")

_lg_run("${L}" ${PE} -- validate)
_lg_has("the planted ledger has no problem but its size (premise)" "1 violation(s)")
_lg_has("the problem is the small plan (premise)" "plan IDs must be unique and contiguous from MG-001")

# ---------------------------------------------------------------- a program that holds the file open, then changes it
if(CMAKE_HOST_WIN32)
    file(READ "${L}" _text_ledger)
    file(READ "${P}" _text_plan)
    foreach(_what ledger plan)
        set(_file "${L}")
        set(_other plan)
        if(_what STREQUAL "plan")
            set(_file "${P}")
            set(_other ledger)
        endif()
        set(_ready "${SCRATCH}/held-${_what}.ready")
        file(WRITE "${SCRATCH}/held-${_what}.cmake"
            "execute_process(COMMAND \"${STANDIN}\" --hold-append \"${_file}\" \"${_ready}\" RESULT_VARIABLE rc)\n"
            "file(WRITE \"${SCRATCH}/held-${_what}.rc\" \"\${rc}\")\n")
        file(WRITE "${SCRATCH}/writer-${_what}.cmake"
            "foreach(i RANGE 600)\n"
            "    if(EXISTS \"${_ready}\")\n        break()\n    endif()\n"
            "    execute_process(COMMAND \"${CMAKE_COMMAND}\" -E sleep 0.1)\nendforeach()\n"
            "execute_process(COMMAND \"${CMAKE_COMMAND}\" -E env \"MG_LEDGER_PATH=${L}\" \"MG_PLAN_PATH=${P}\" "
            "\"${MG_LEDGER}\" --root \"${REPO}\" allocate --apply --name \"Held file\" --slug held-file --deps none "
            "--scope s --acceptance a --note n\n"
            "    OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE rc)\n"
            "file(WRITE \"${SCRATCH}/writer-${_what}.out\" \"exit \${rc}\\n\${o}\${e}\")\n")
        execute_process(COMMAND "${CMAKE_COMMAND}" -E env ${_unset} "${CMAKE_COMMAND}" -P "${SCRATCH}/held-${_what}.cmake"
                        COMMAND "${CMAKE_COMMAND}" -E env ${_unset} "${CMAKE_COMMAND}" -P "${SCRATCH}/writer-${_what}.cmake"
                        TIMEOUT 200)
        file(READ "${SCRATCH}/held-${_what}.rc" _hrc)
        file(READ "${SCRATCH}/writer-${_what}.out" out)
        _lg_check("held ${_what}: the other program changed the file during the tries (premise)" "_hrc STREQUAL \"0\"")
        _lg_has("held ${_what}: allocate exit 1" "exit 1\n")
        _lg_has("held ${_what}: allocate says the ${_what} changed" "stale ${_what}: ")
        file(READ "${L}" _now_ledger)
        file(READ "${P}" _now_plan)
        set(_want "${_text_${_what}}\n")
        _lg_check("held ${_what}: the other program's change is kept" "_now_${_what} STREQUAL _want")
        _lg_check("held ${_what}: the ${_other} is as it was" "_now_${_other} STREQUAL _text_${_other}")
        file(GLOB _tmp "${SCRATCH}/*.tmp")
        _lg_check("held ${_what}: no temporary file is left" "\"${_tmp}\" STREQUAL \"\"")
        file(WRITE "${L}" "${_text_ledger}")
        file(WRITE "${P}" "${_text_plan}")
    endforeach()
else()
    message(STATUS "held file cases: not run on this host (an open file can be replaced at once)")
endif()

# ---------------------------------------------------------------- a crash between the plan and the ledger, and the repair
set(ONE --deps none --scope s --acceptance a --note n)
_lg_run("${L}" ${PE} MG_LEDGER_TEST_FAULT=after-plan -- allocate --apply --name "Late crash" --slug late-crash ${ONE})
_lg_check("crash after the plan write exit 3" "rc EQUAL 3")
file(SHA256 "${P}" _p0)
_lg_run("${L}" ${PE} -- allocate --apply --name "After crash" --slug after-crash ${ONE})
_lg_check("allocate after the crash exit 1" "rc EQUAL 1")
_lg_has("allocate names the id without a record" "REFUSED plan ids without a ledger record: MG-004 (1;")
_lg_has("allocate names the repair" "delete these entries (each heading with its **Dependency:** line)")
file(SHA256 "${P}" _p1)
_lg_check("the refused allocation leaves the plan" "_p1 STREQUAL _p0")
_lg_run("${L}" ${PE} -- validate)
_lg_has("validate names the id without a record" "ERROR plan ids without a ledger record: MG-004 (1;")
file(READ "${P}" _pt)
string(FIND "${_pt}" "#### MG-004 " _at)
_lg_check("the plan holds the entry without a record (premise)" "NOT _at EQUAL -1")
string(SUBSTRING "${_pt}" 0 ${_at} _pt)
file(WRITE "${P}" "${_pt}")
_lg_run("${L}" ${PE} -- allocate)
_lg_has("allocate after the repair offers the id again" "next free id: MG-004\n")

# ---------------------------------------------------------------- three programs at once, four writes each
# each runs in its own cmake -P script that writes to a file, so no process reads another one's output
file(WRITE "${SCRATCH}/note.tsv" "MG-001\tplanted note\n")
set(_run_w1 "allocate --apply --name \"One \${i}\" --slug one-\${i} --deps none --scope s --acceptance a --note n")
set(_run_w2 "allocate --apply --name \"Two \${i}\" --slug two-\${i} --deps none --scope s --acceptance a --note n")
set(_run_w3 "note --from-tsv \"${SCRATCH}/note.tsv\" --apply")
set(_start)
foreach(_w w1 w2 w3)
    file(WRITE "${SCRATCH}/${_w}.cmake"
        "set(all \"\")\nset(good 0)\nforeach(i RANGE 1 4)\n"
        "    execute_process(COMMAND \"${CMAKE_COMMAND}\" -E env \"MG_LEDGER_PATH=${L}\" \"MG_PLAN_PATH=${P}\" "
        "\"${MG_LEDGER}\" --root \"${REPO}\" ${_run_${_w}}\n"
        "        OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE rc)\n"
        "    string(APPEND all \"exit \${rc}\\n\${o}\${e}\")\n"
        "    if(rc STREQUAL \"0\")\n        math(EXPR good \"\${good} + 1\")\n    endif()\nendforeach()\n"
        "file(WRITE \"${SCRATCH}/${_w}.out\" \"written \${good} of 4\\n\${all}\")\n")
    list(APPEND _start COMMAND "${CMAKE_COMMAND}" -E env ${_unset} "${CMAKE_COMMAND}" -P "${SCRATCH}/${_w}.cmake")
endforeach()
execute_process(${_start} TIMEOUT 200)
foreach(_w w1 w2 w3)
    set(out "no result")
    if(EXISTS "${SCRATCH}/${_w}.out")
        file(READ "${SCRATCH}/${_w}.out" out)
    endif()
    _lg_has("${_w} of three programs at once: every write reported as done" "written 4 of 4\n")
endforeach()
file(READ "${L}" J1)
file(READ "${P}" _pt)
string(JSON _n LENGTH "${J1}" features)
string(JSON _count GET "${J1}" backlog count)
_lg_check("three records and the eight new ones, all counted" "_n EQUAL 11 AND _count EQUAL 11")
if(_n EQUAL 11)
    set(_ids)
    set(_names)
    foreach(_i RANGE 3 10)
        string(JSON _id GET "${J1}" features ${_i} id)
        string(JSON _name GET "${J1}" features ${_i} name)
        list(APPEND _ids "${_id}")
        list(APPEND _names "${_name}")
        string(FIND "${_pt}" "#### ${_id} ${EM} ${_name}\n" _at)
        _lg_check("${_id} (${_name}): the plan has the same entry" "NOT _at EQUAL -1")
    endforeach()
    list(JOIN _ids " " _ids)
    _lg_check("eight ids of their own, in order"
        "_ids STREQUAL \"MG-004 MG-005 MG-006 MG-007 MG-008 MG-009 MG-010 MG-011\"")
    list(SORT _names)
    list(JOIN _names "|" _names)
    _lg_check("every record is there" "_names STREQUAL \"One 1|One 2|One 3|One 4|Two 1|Two 2|Two 3|Two 4\"")
endif()
string(JSON _notes LENGTH "${J1}" features 0 notes)
_lg_check("the four notes written at the same time are there" "_notes EQUAL 4")
_lg_run("${L}" ${PE} -- validate)
_lg_has("validate finds nothing new after the three programs" "1 violation(s)")
_lg_finish()
