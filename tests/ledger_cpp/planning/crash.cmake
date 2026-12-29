# The ledger crash and concurrency test (MG-3434, second review): several mg_ledger processes at once all land; a process
# that dies while it holds the lock does not block the next one; a failed ledger save gives the plan its old bytes back;
# a crash before the plan's replace leaves the plan whole; a crash between the plan and the ledger is reported by validate
# and allocate with the ids and the repair, and the repair works; a writer that ignores the lock is seen by the second
# hash check; a program that holds the ledger or the plan open and changes it while the replace is being tried again keeps
# its change (Windows only: elsewhere an open file can be replaced at once); a lock that cannot be created is reported at
# once; a fixed time is announced; the dry runs of allocate and note refuse what --apply refuses; a test switch without the marker file is
# refused. Every case runs on COPIES under SCRATCH; the repository files are never written.
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> -DSTANDIN=<mg_start_failure_standin> [-DCASES=saves|race]
# CASES=saves runs only the failed save and the crash before the plan's replace, CASES=race only the late race and the lock that
# cannot be created (ledger_cpp.crash_saves and ledger_cpp.crash_race, in the gate); without CASES every case runs.
cmake_minimum_required(VERSION 3.28)
if(NOT DEFINED CASES)
    set(CASES "")
elseif(NOT CASES MATCHES "^(saves|race)$")
    message(FATAL_ERROR "crash.cmake: -DCASES must be saves or race, not '${CASES}'")
endif()
set(DRIVER crash.cmake)
include("${CMAKE_CURRENT_LIST_DIR}/common.cmake")

set(_live_backlog "${REPO}/docs/lab/engineering/backlog/plan.md")
file(SHA256 "${_live_backlog}" _live_before)
set(NOW "MG_LEDGER_NOW=2026-12-12T20:00:00+00:00")
set(T "\t")

# One ledger copy and one plan copy (the plan as parseSpec reads it by default) (common.cmake marks SCRATCH as a folder of test copies)
set(L "${SCRATCH}/ledger.json")
set(P "${SCRATCH}/plan.md")
_lg_copy_live("${L}")
file(READ "${REPO}/docs/lab/engineering/autocreator.md" _a)
file(READ "${LEDGER_PLAN_FILE}" _b)
file(READ "${_live_backlog}" _c)
file(WRITE "${P}" "${_a}\n${_b}\n${_c}")
set(PE ${NOW} "MG_PLAN_PATH=${P}")
set(ONE --deps none --scope s --acceptance a --note n)

# _hash(var): the ledger copy and the plan copy together
macro(_hash var)
    file(SHA256 "${L}" _h1)
    file(SHA256 "${P}" _h2)
    set(${var} "${_h1}${_h2}")
endmacro()

file(READ "${L}" J0)

# ---------------------------------------------------------------- the two parts that the gate runs on their own (CASES)
# A run of mg_ledger on a copy of the ledger takes about 3 s, so each part holds two. Every case leaves both copies as it
# found them, so the parts need nothing from each other or from the cases below.
if(CASES STREQUAL "" OR CASES STREQUAL "saves")
    # ---------------------------------------------------------------- a failed ledger save puts the plan back
    _hash(_s0)
    _lg_run("${L}" ${PE} MG_LEDGER_TEST_FAULT=ledger-save -- allocate --apply --name "Failed save" --slug failed-save ${ONE})
    _lg_check("failed ledger save exit 1" "rc EQUAL 1")
    _lg_has("failed ledger save named" "planted failure")
    _hash(_s1)
    _lg_check("failed ledger save leaves ledger and plan as they were" "\"${_s1}\" STREQUAL \"${_s0}\"")
    file(GLOB _tmp "${SCRATCH}/*.tmp")
    _lg_check("failed ledger save leaves no temporary file" "\"${_tmp}\" STREQUAL \"\"")

    # ---------------------------------------------------------------- a crash before the plan's replace
    _lg_run("${L}" ${PE} MG_LEDGER_TEST_FAULT=before-plan -- allocate --apply --name "Early crash" --slug early-crash ${ONE})
    _lg_check("crash before the plan's replace exit 3" "rc EQUAL 3")
    _hash(_s1)
    _lg_check("crash before the plan's replace leaves ledger and plan whole" "\"${_s1}\" STREQUAL \"${_s0}\"")
    # The crash comes after the new plan was written beside the old one (the check runs before every replace attempt), so
    # the only trace is that one temporary file, holding the new entry; it is removed here so later cases start clean.
    file(GLOB _tmp "${SCRATCH}/*.tmp")
    list(LENGTH _tmp _ntmp)
    _lg_check("crash before the plan's replace leaves only one temporary file" "_ntmp EQUAL 1")
    if(_ntmp EQUAL 1)
        file(READ "${_tmp}" _tt)
        string(FIND "${_tt}" "Early crash" _tpos)
        _lg_check("crash before the plan's replace: the temporary file is the new plan" "NOT _tpos EQUAL -1")
    endif()
    file(REMOVE ${_tmp})
endif()
if(CASES STREQUAL "" OR CASES STREQUAL "race")
    # ---------------------------------------------------------------- a writer that ignores the lock, seen just before the replace
    set(OTHER "${SCRATCH}/other.json")
    string(JSON _o SET "${J0}" updated_utc "\"2026-12-09T00:00:00Z\"")
    file(WRITE "${OTHER}" "${_o}")
    file(SHA256 "${OTHER}" _ho)
    file(SHA256 "${P}" _p0)
    _lg_run("${L}" ${PE} "MG_LEDGER_TEST_RACE_FROM=${OTHER}" MG_LEDGER_TEST_FAULT=late-race -- allocate --apply
        --name "Late race" --slug late-race ${ONE})
    _lg_check("late race exit 1" "rc EQUAL 1")
    _lg_has("late race message" "stale ledger: expected ")
    file(SHA256 "${L}" _hl)
    file(SHA256 "${P}" _p1)
    _lg_check("late race keeps the other writer's ledger and the old plan" "\"${_hl}${_p1}\" STREQUAL \"${_ho}${_p0}\"")
    file(WRITE "${L}" "${J0}")

    # ---------------------------------------------------------------- a lock that cannot be created
    _hash(_s0)
    _lg_run("${L}" ${PE} MG_LEDGER_TEST_FAULT=no-lock -- allocate --apply --name "No lock" --slug no-lock ${ONE})
    _lg_check("no lock exit 1" "rc EQUAL 1")
    _lg_has("no lock is said at once" "the system could not create the lock of ")
    _lg_lacks("no lock blames no other run" "another run")
    _hash(_s1)
    _lg_check("no lock writes nothing" "\"${_s1}\" STREQUAL \"${_s0}\"")
endif()
if(NOT CASES STREQUAL "")
    file(SHA256 "${_live_backlog}" _live_after)
    _lg_check("repository plan untouched" "\"${_live_after}\" STREQUAL \"${_live_before}\"")
    _lg_finish()
    return()
endif()

_lg_run("${L}" ${PE} -- allocate)
string(REGEX MATCH "next free id: MG-([0-9]+)" _m "${out}")
set(N0 "${CMAKE_MATCH_1}")
_lg_check("next free id known (premise)" "NOT \"${N0}\" STREQUAL \"\"")
math(EXPR N1 "${N0} + 1")
string(JSON _count0 GET "${J0}" backlog count)

# ---------------------------------------------------------------- dry runs refuse what --apply refuses
# a ledger with one planted problem (MG-001 has an unknown state): note names it, dry run and --apply alike
string(JSON _bad SET "${J0}" features 0 state "\"no_such_state\"")
file(MAKE_DIRECTORY "${SCRATCH}/dry")
set(LB "${SCRATCH}/dry/ledger.json")
file(WRITE "${LB}" "${_bad}")
file(WRITE "${SCRATCH}/note.tsv" "MG-001${T}planted note\n")
_lg_run("${LB}" ${PE} -- note --from-tsv "${SCRATCH}/note.tsv" --apply)
_lg_check("note --apply with a validator problem exit 1" "rc EQUAL 1")
_lg_has("note --apply names the validator problem" "REFUSED validator: MG-001:")
_lg_run("${LB}" ${PE} -- note --from-tsv "${SCRATCH}/note.tsv")
_lg_check("note dry run with the same problem exit 1" "rc EQUAL 1")
_lg_has("note dry run names the validator problem" "REFUSED validator: MG-001:")
# a backlog count one too high: only the validator compares the declared records with the plan
math(EXPR _high "${_count0} + 1")
string(JSON _bad SET "${J0}" backlog count ${_high})
file(WRITE "${LB}" "${_bad}")
file(WRITE "${SCRATCH}/row.tsv" "K1${T}Dry entry${T}dry-entry${T}none${T}s${T}a${T}n\n")
foreach(_form "--from-tsv;${SCRATCH}/row.tsv" "--name;Dry entry;--slug;dry-entry;${ONE}")
    list(GET _form 0 _what)
    _lg_run("${LB}" ${PE} -- allocate ${_form})
    _lg_check("allocate ${_what} dry run with a validator problem exit 1" "rc EQUAL 1")
    _lg_has("allocate ${_what} dry run names the validator problem" "REFUSED validator: ")
endforeach()

# ---------------------------------------------------------------- a program that holds the file open, then changes it
if(CMAKE_HOST_WIN32)
    foreach(_what ledger plan)
        set(_file "${L}")
        if(_what STREQUAL "plan")
            set(_file "${P}")
        endif()
        file(READ "${P}" _pt)
        file(COPY_FILE "${L}" "${SCRATCH}/held-ledger.keep")
        file(COPY_FILE "${P}" "${SCRATCH}/held-plan.keep")
        file(SHA256 "${L}" _hl)
        file(SHA256 "${P}" _hp)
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
            "    OUTPUT_FILE \"${SCRATCH}/writer-${_what}.out\" ERROR_FILE \"${SCRATCH}/writer-${_what}.err\" RESULT_VARIABLE rc)\n"
            "file(WRITE \"${SCRATCH}/writer-${_what}.rc\" \"\${rc}\")\n")
        execute_process(COMMAND "${CMAKE_COMMAND}" -E env ${_unset} "${CMAKE_COMMAND}" -P "${SCRATCH}/held-${_what}.cmake"
                        COMMAND "${CMAKE_COMMAND}" -E env ${_unset} "${CMAKE_COMMAND}" -P "${SCRATCH}/writer-${_what}.cmake"
                        TIMEOUT 600)
        file(READ "${SCRATCH}/held-${_what}.rc" _hrc)
        file(READ "${SCRATCH}/writer-${_what}.rc" rc)
        file(READ "${SCRATCH}/writer-${_what}.out" out)
        file(READ "${SCRATCH}/writer-${_what}.err" _e)
        string(APPEND out "${_e}")
        _lg_check("held ${_what}: the other program changed the file during the tries (premise)" "_hrc EQUAL 0")
        _lg_check("held ${_what}: allocate exit 1" "rc EQUAL 1")
        _lg_has("held ${_what}: allocate says the ${_what} changed" "stale ${_what}: ")
        file(SHA256 "${L}" _hl1)
        file(SHA256 "${P}" _hp1)
        file(READ "${_file}" _after)
        if(_what STREQUAL "ledger")
            set(_want "${J0}\n")
            set(_same "\"${_hp1}\" STREQUAL \"${_hp}\"")
        else()
            set(_want "${_pt}\n")
            set(_same "\"${_hl1}\" STREQUAL \"${_hl}\"")
        endif()
        _lg_check("held ${_what}: the other program's change is kept" "_after STREQUAL _want")
        _lg_check("held ${_what}: the other file is as it was" "${_same}")
        file(GLOB _tmp "${SCRATCH}/*.tmp")
        _lg_check("held ${_what}: no temporary file is left" "\"${_tmp}\" STREQUAL \"\"")
        file(COPY_FILE "${SCRATCH}/held-ledger.keep" "${L}")
        file(COPY_FILE "${SCRATCH}/held-plan.keep" "${P}")
    endforeach()
else()
    message(STATUS "held file cases: not run on this host (an open file can be replaced at once)")
endif()

# ---------------------------------------------------------------- a fixed time is announced
_lg_run("${L}" ${PE} -- allocate --name "Fixed time" --slug fixed-time ${ONE})
_lg_has("a fixed time is announced" "mg_ledger: warning: MG_LEDGER_NOW is set")
_lg_run("${L}" "MG_PLAN_PATH=${P}" -- allocate --name "Fixed time" --slug fixed-time ${ONE})
_lg_lacks("no fixed time, no warning" "MG_LEDGER_NOW")

# ---------------------------------------------------------------- a crash between the plan and the ledger, and the repair
_lg_run("${L}" ${PE} MG_LEDGER_TEST_FAULT=after-plan -- allocate --apply --name "Late crash" --slug late-crash ${ONE})
_lg_check("crash after the plan write exit 3" "rc EQUAL 3")
set(_orphan "plan ids without a ledger record: MG-${N0} (1;")
# this run also shows that the dead process's lock does not block: it has to write
_hash(_s0)
_lg_run("${L}" ${PE} -- allocate --apply --name "After crash" --slug after-crash ${ONE})
_lg_check("allocate after the crash exit 1" "rc EQUAL 1")
_lg_has("allocate names the id without a record" "REFUSED ${_orphan}")
_lg_has("allocate names the repair: validate again first" "repair: (1) run mg_ledger validate again;")
_lg_has("allocate names the repair: look for the records in git" "(git log --all --oneline -S MG-${N0} -- .autonomy/ledger.json)")
_lg_has("allocate names the repair: delete only when no commit has them" "(3) only when no commit has them, delete these entries")
_lg_lacks("the dead process's lock does not block" "waiting for it")
_lg_run("${L}" ${PE} -- allocate)
_lg_has("the plain dry run gives the same message" "REFUSED ${_orphan}")
_lg_run("${L}" ${PE} -- allocate --from-tsv "${SCRATCH}/row.tsv")
_lg_has("the batch dry run gives the same message" "REFUSED ${_orphan}")
_hash(_s1)
_lg_check("the refused allocations write nothing" "\"${_s1}\" STREQUAL \"${_s0}\"")
_lg_run("${L}" ${PE} -- validate)
_lg_check("validate after the crash exit 1" "rc EQUAL 1")
_lg_has("validate names the id without a record" "ERROR ${_orphan}")
# the repair: the entry is deleted from its heading on (it is the last one)
file(READ "${P}" _pt)
string(FIND "${_pt}" "#### MG-${N0} " _at)
_lg_check("the plan holds the entry without a record (premise)" "NOT _at EQUAL -1")
string(SUBSTRING "${_pt}" 0 ${_at} _pt)
file(WRITE "${P}" "${_pt}")
_lg_run("${L}" ${PE} -- validate)
_lg_lacks("validate after the repair" "plan ids without a ledger record")
_lg_run("${L}" ${PE} -- allocate)
_lg_has("allocate after the repair offers the id again" "next free id: MG-${N0}\n")

# ---------------------------------------------------------------- three processes at once
# each runs in its own cmake -P script that writes to a file, so no process reads another one's output
function(_writer_script name)
    string(JOIN "\" \"" _args ${ARGN})
    file(WRITE "${SCRATCH}/${name}.cmake"
        "execute_process(COMMAND \"${CMAKE_COMMAND}\" -E env \"MG_LEDGER_PATH=${L}\" \"MG_PLAN_PATH=${P}\" "
        "\"${MG_LEDGER}\" --root \"${REPO}\" \"${_args}\"\n"
        "    OUTPUT_FILE \"${SCRATCH}/${name}.out\" ERROR_FILE \"${SCRATCH}/${name}.err\" RESULT_VARIABLE rc)\n"
        "file(WRITE \"${SCRATCH}/${name}.rc\" \"\${rc}\")\n")
endfunction()
_writer_script(w1 allocate --apply --name "Writer one" --slug writer-one ${ONE})
_writer_script(w2 allocate --apply --name "Writer two" --slug writer-two ${ONE})
_writer_script(w3 note --from-tsv "${SCRATCH}/note.tsv" --apply)
execute_process(COMMAND "${CMAKE_COMMAND}" -E env ${_unset} "${CMAKE_COMMAND}" -P "${SCRATCH}/w1.cmake"
                COMMAND "${CMAKE_COMMAND}" -E env ${_unset} "${CMAKE_COMMAND}" -P "${SCRATCH}/w2.cmake"
                COMMAND "${CMAKE_COMMAND}" -E env ${_unset} "${CMAKE_COMMAND}" -P "${SCRATCH}/w3.cmake"
                TIMEOUT 900)
foreach(_w w1 w2 w3)
    set(rc "no result")
    if(EXISTS "${SCRATCH}/${_w}.rc")
        file(READ "${SCRATCH}/${_w}.rc" rc)
    endif()
    set(out "")
    foreach(_f out err)
        if(EXISTS "${SCRATCH}/${_w}.${_f}")
            file(READ "${SCRATCH}/${_w}.${_f}" _t)
            string(APPEND out "${_t}")
        endif()
    endforeach()
    _lg_check("${_w} of three writers at once exit 0" "\"${rc}\" STREQUAL \"0\"")
endforeach()
file(READ "${L}" J1)
string(JSON _count1 GET "${J1}" backlog count)
math(EXPR _want "${_count0} + 2")
_lg_check("both allocations at once are counted" "_count1 EQUAL _want")
string(JSON _n LENGTH "${J1}" features)
math(EXPR _i0 "${_n} - 2")
math(EXPR _i1 "${_n} - 1")
string(JSON _id0 GET "${J1}" features ${_i0} id)
string(JSON _id1 GET "${J1}" features ${_i1} id)
_lg_check("the two allocations have ids of their own" "\"${_id0} ${_id1}\" STREQUAL \"MG-${N0} MG-${N1}\"")
string(JSON _na GET "${J1}" features ${_i0} name)
string(JSON _nb GET "${J1}" features ${_i1} name)
set(_names "${_na}|${_nb}")
_lg_check("both records are there" "_names STREQUAL \"Writer one|Writer two\" OR _names STREQUAL \"Writer two|Writer one\"")
string(JSON _notes GET "${J1}" features 0 notes)
string(FIND "${_notes}" "planted note" _at)
_lg_check("the note written at the same time is there" "NOT _at EQUAL -1")
_lg_run("${L}" ${PE} -- validate)
_lg_lacks("no plan entry without a record after the three writers" "plan ids without a ledger record")
_lg_lacks("the id range is right after the three writers" "feature IDs must be exactly")

# ---------------------------------------------------------------- test switches need the marker file
file(MAKE_DIRECTORY "${SCRATCH}/real")
set(LR "${SCRATCH}/real/ledger.json")
set(PR "${SCRATCH}/real/plan.md")
file(COPY_FILE "${L}" "${LR}")
file(COPY_FILE "${P}" "${PR}")
file(SHA256 "${LR}" _r0)
file(SHA256 "${PR}" _q0)
foreach(_s "MG_LEDGER_TEST_RACE_FROM=${OTHER}" "MG_PLAN_TEST_RACE_FROM=${OTHER}" "MG_LEDGER_TEST_FAULT=after-plan")
    string(REGEX REPLACE "=.*" "" _name "${_s}")
    _lg_run("${LR}" ${NOW} "MG_PLAN_PATH=${PR}" "${_s}" -- allocate --apply --name X --slug x ${ONE})
    _lg_check("${_name} without the marker exit 1" "rc EQUAL 1")
    _lg_has("${_name} without the marker refused" "${_name} is a test switch")
    file(SHA256 "${LR}" _r1)
    file(SHA256 "${PR}" _q1)
    _lg_check("${_name} without the marker writes nothing" "\"${_r1}${_q1}\" STREQUAL \"${_r0}${_q0}\"")
endforeach()
foreach(_d .autonomy docs/lab/engineering docs/lab/engineering/backlog)
    _lg_check("the repository has no marker file in ${_d}" "NOT EXISTS \"${REPO}/${_d}/mg_ledger_test_copy\"")
endforeach()

file(SHA256 "${_live_backlog}" _live_after)
_lg_check("repository plan untouched" "\"${_live_after}\" STREQUAL \"${_live_before}\"")
_lg_finish()
