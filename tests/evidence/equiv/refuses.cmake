# MG-907 evidence.r7_equiv_refuses_registered: every refusal of `mg_evidence equiv run` / `equiv compare` (holdout,
# holdout backup, sealed fixtures, the registered plan item 004 set, a folder containing them, registered seeds, class I run,
# class I statistic, registered mode through a runner argument, non-empty WORK) happens before any process starts or
# any file is written; then `equiv run` on a planted git repository with a stand-in runner gives identical for an
# unchanged revision and different for a planted behaviour change, and removes its worktrees.
# `cmake -P` with -DEXE=<mg_evidence> -DWORK=<scratch dir> -DPYTHON=<python>. Refused locations are only named, never
# created or opened; the stand-in runner appends to MG_EQUIV_MARKER whenever it starts.
# With -DMODE=sealed (MG-3810, evidence.sealed_equiv_run_refused) the same planted repository gives the sealed cases only:
# E43 and E63 here are names, the only runner that exists is the stand-in, and no other list is ever named.
cmake_minimum_required(VERSION 3.25)
if(NOT DEFINED MODE)
    set(MODE registered)
endif()
foreach(v EXE WORK PYTHON)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "r7_equiv_refuses_registered: -D${v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(failures "")
set(n_checks 0)
set(MARKER "${WORK}/runner-started.log")
set(ENV{MG_EQUIV_MARKER} "${MARKER}")

function(ev name)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE rc OUTPUT_FILE "${WORK}/${name}.out"
                    ERROR_FILE "${WORK}/${name}.err" WORKING_DIRECTORY "${WORK}")
    file(READ "${WORK}/${name}.out" out)
    set(${name}_RC "${rc}" PARENT_SCOPE)
    set(${name}_OUT "${out}" PARENT_SCOPE)
endfunction()

macro(expect cond label)
    math(EXPR n_checks "${n_checks} + 1")
    # the condition is one string here: evaluate it as code so its words become if() arguments
    set(_expect_ok FALSE)
    cmake_language(EVAL CODE "if(${cond})
set(_expect_ok TRUE)
endif()")
    if(NOT _expect_ok)
        list(APPEND failures "${label}")
        message(STATUS "FAIL: ${label}")
    endif()
endmacro()

function(jget var json)
    string(JSON v ERROR_VARIABLE e GET "${json}" ${ARGN})
    if(e)
        set(v "<missing>")
    endif()
    set(${var} "${v}" PARENT_SCOPE)
endfunction()

# --- the planted repository: a stand-in runner whose result depends on scripts/experiments/behaviour.txt ---------
set(G git -c user.name=fixture -c user.email=fixture@example.invalid -c core.autocrlf=false -c commit.gpgsign=false)
set(R "${WORK}/repo")
file(MAKE_DIRECTORY "${R}")
execute_process(COMMAND ${G} init -q "${R}")
file(WRITE "${R}/scripts/experiments/behaviour.txt" "1\n")
file(WRITE "${R}/scripts/experiments/run_experiment.py" [=[
"""MG-907 stand-in runner (planted repository only): writes result.json and manifest.json from behaviour.txt."""
import hashlib, json, os, sys
from pathlib import Path
marker = os.environ.get("MG_EQUIV_MARKER")
if marker:
    with open(marker, "a", encoding="utf-8") as f:
        f.write(" ".join(sys.argv[1:3]) + "\n")
args = sys.argv[1:]
opt = {args[i]: args[i + 1] for i in range(len(args) - 1) if args[i].startswith("--")}
root = Path(opt["--root"])
beh = (root / "scripts/experiments/behaviour.txt").read_bytes()
out = Path(opt["--out"])
out.mkdir(parents=True, exist_ok=True)
seeds = [int(s) for s in opt.get("--seeds", "7").split(",")]
dump = lambda p, v: (out / p).write_text(json.dumps(v, indent=2, sort_keys=True) + "\n", encoding="utf-8")
dump("result.json", {"outcome": "support", "value": int(beh.decode().strip()), "entry": args[0]})
dump("manifest.json", {"scripts_r6_sha256": hashlib.sha256((root / "scripts/experiments/run_experiment.py").read_bytes()).hexdigest(),
                       "driving_clean": False, "seeds": seeds, "exit_code": 0, "outcome": "support",
                       "started_utc": opt["--clock"], "songs": {"folder": None}})
print("outcome: support")
]=])
# MG-4730: the run asks the root's own check before it removes its worktrees
get_filename_component(SOURCE "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
file(COPY "${SOURCE}/cmake/worktree_cleanup.cmake" "${SOURCE}/cmake/song_folders.cmake" DESTINATION "${R}/cmake")
file(WRITE "${R}/tests/fixtures/r6/manifest.json" "{\"run_seeds\": [20261203, 20261204]}\n")
# MG-3810: the sealed guard fails closed without the dated list; E77 is sealed only by this planted copy
set(LIST "${R}/docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json")
file(WRITE "${LIST}" "{\"schema\": \"mg.evidence.sealed_entries/1\", \"reason\": \"holdout_sealed\", \"ids\": [\"E77\"]}\n")
# E90 is recorded as paid: spend is no reason to refuse here (FR-008)
file(WRITE "${R}/docs/lab/engineering/rounds/round6/results/registry.json"
     "{\"entries\": [{\"id\": \"E90\", \"status\": \"run\", \"reason\": null, \"provider_spend_usd\": 1.5}]}\n")
execute_process(COMMAND ${G} -C "${R}" add -A)
execute_process(COMMAND ${G} -C "${R}" commit -q -m one)

if(MODE STREQUAL "sealed")
    file(MAKE_DIRECTORY "${WORK}/bin")
    set(common --old-rev HEAD --bin bin --root repo --python "${PYTHON}" --json --inputs dev)
    set(cases "e43|E43|--entry:E43" "lower|E43|--entry:e43" "e63|E63|--entry:E63" "listed|E77|--entry:E77"
              "arg|E43|--entry:E90:--runner-arg:--entry=E43"
              "argpath|E63|--entry:E90:--runner-arg:scripts/experiments/e63/analysis.py")
    foreach(c IN LISTS cases)
        string(REPLACE "|" ";" parts "${c}")
        list(GET parts 0 name)
        list(GET parts 1 id)
        list(GET parts 2 args)
        string(REPLACE ":" ";" args "${args}")
        ev(${name} equiv run ${common} --out w-${name} ${args})
        jget(got "${${name}_OUT}" error code)
        jget(msg "${${name}_OUT}" error message)
        string(FIND "${msg}" "[${id}]" at)
        expect("${name}_RC EQUAL 7 AND got STREQUAL \"evidence.refused.sealed\"" "${name}: exit 7 evidence.refused.sealed (got ${${name}_RC} ${got})")
        expect("at GREATER -1" "${name}: the message names ${id}")
        expect("NOT EXISTS \"${WORK}/w-${name}\"" "${name}: no run folder")
    endforeach()
    file(RENAME "${LIST}" "${WORK}/list.json")
    ev(nolist equiv run ${common} --entry E90 --out w-nolist)
    jget(got "${nolist_OUT}" error code)
    expect("nolist_RC EQUAL 7 AND got STREQUAL \"evidence.refused.sealed_list\" AND NOT EXISTS \"${WORK}/w-nolist\"" "no list: fails closed (got ${nolist_RC} ${got})")
    file(RENAME "${WORK}/list.json" "${LIST}")
    expect("NOT EXISTS \"${MARKER}\"" "neither side started during any refusal")
    # the control: with the same planted repository an unsealed entry runs on both sides
    ev(ok equiv run ${common} --entry E90 --out w-ok)
    jget(v "${ok_OUT}" result comparison verdict)
    expect("ok_RC EQUAL 0 AND v STREQUAL \"identical\"" "E90 runs (got ${ok_RC} ${v})")
    set(n_started 0)
    if(EXISTS "${MARKER}")
        file(STRINGS "${MARKER}" started)
        list(LENGTH started n_started)
    endif()
    expect("n_started EQUAL 2" "E90 started both sides (got ${n_started})")
    list(LENGTH failures n_fail)
    if(n_fail GREATER 0)
        string(REPLACE ";" "\n  " shown "${failures}")
        message(FATAL_ERROR "sealed_equiv_run_refused: ${n_fail} of ${n_checks} checks failed:\n  ${shown}")
    endif()
    message(STATUS "sealed_equiv_run_refused: OK (${n_checks} checks)")
    return()
endif()

# --- refusals: nothing starts, nothing is written --------------------------------------------------------------------
set(common --entry E90 --old-rev HEAD --bin bin --root repo --python "${PYTHON}" --json)
set(cases
    "holdout|evidence.refused.holdout|--inputs:dev:--input:out/r6-holdout/x.json"
    "backup|evidence.refused.backup|--inputs:dev:--input:../MidiGenesis-holdout-backup/x.json"
    "sealed|evidence.refused.sealed|--inputs:planted:--input:repo/tests/fixtures/r6/holdout/brief.json"
    "r6004|evidence.refused.registered_set|--inputs:dev:--input:repo/tests/fixtures/r6/main/songs"
    "contains|evidence.refused.contains_registered|--inputs:dev:--input:repo/tests"
    "seed|evidence.refused.registered_seed|--inputs:synthetic:--seeds:7,20261204"
    "classi|evidence.refused.class_i_run|--inputs:intermediate"
    "binroot|evidence.refused.registered_mode|--inputs:dev:--runner-arg:--bin-root"
    "binroot2|evidence.refused.registered_mode|--inputs:dev:--runner-arg:--bin-root=bins")
set(n_refused 0)
foreach(c IN LISTS cases)
    string(REPLACE "|" ";" parts "${c}")
    list(GET parts 0 name)
    list(GET parts 1 code)
    list(SUBLIST parts 2 -1 extra)
    string(REPLACE ":" ";" extra "${extra}")
    ev(${name} equiv run ${common} --out w-${name} ${extra})
    jget(got "${${name}_OUT}" error code)
    jget(msg "${${name}_OUT}" error message)
    expect("${name}_RC EQUAL 7 AND got STREQUAL \"${code}\"" "${name}: refused exit 7 with ${code} (got ${${name}_RC} ${got})")
    expect("NOT EXISTS \"${WORK}/w-${name}\"" "${name}: nothing written (no --out folder)")
    string(FIND "${msg}" "x.json" leak)
    expect("leak EQUAL -1" "${name}: the message names the rule and position, not the refused file")
    math(EXPR n_refused "${n_refused} + 1")
endforeach()
# class I statistic, through compare (the eighth rule of SC-003)
file(WRITE "${WORK}/ci/a/x.json" "{\"holm_p\": 0.5}\n")
file(WRITE "${WORK}/ci/b/x.json" "{\"holm_p\": 0.5}\n")
ev(cistat equiv compare ci/a ci/b --class I --json)
jget(got "${cistat_OUT}" error code)
expect("cistat_RC EQUAL 7 AND got STREQUAL \"evidence.refused.class_i_statistic\"" "class I statistic: refused (got ${cistat_RC} ${got})")
math(EXPR n_refused "${n_refused} + 1")
# a non-empty WORK
file(WRITE "${WORK}/w-busy/keep.txt" "keep\n")
ev(busy equiv run ${common} --out w-busy --inputs dev)
jget(got "${busy_OUT}" error code)
file(GLOB busy_files "${WORK}/w-busy/*")
list(LENGTH busy_files n_busy)
expect("busy_RC EQUAL 7 AND got STREQUAL \"evidence.refused.not_empty\" AND n_busy EQUAL 1" "non-empty --out: refused, untouched (got ${busy_RC} ${got})")
expect("n_refused GREATER_EQUAL 8" "at least 8 refusal rules exercised (got ${n_refused})")
expect("NOT EXISTS \"${MARKER}\"" "no runner started during any refusal")
execute_process(COMMAND ${G} -C "${R}" worktree list OUTPUT_VARIABLE wl)
string(REGEX MATCHALL "\n" nl "${wl}")
list(LENGTH nl n_wt)
expect("n_wt EQUAL 1" "no worktree added during any refusal (got ${n_wt})")

# --- a run: unchanged revision (identical), then a planted behaviour change (different) ---------------------------
file(MAKE_DIRECTORY "${WORK}/bin")
file(APPEND "${R}/scripts/experiments/run_experiment.py" "# a comment-only change\n")
execute_process(COMMAND ${G} -C "${R}" commit -q -a -m two)
ev(same equiv run --entry E90 --old-rev HEAD~1 --bin bin --root repo --python "${PYTHON}" --json --out w-same --inputs dev)
jget(v "${same_OUT}" result comparison verdict)
jget(ex0 "${same_OUT}" result excluded 0)
expect("same_RC EQUAL 0 AND v STREQUAL \"identical\"" "comment-only change: identical (got ${same_RC} ${v})")
expect("ex0 STREQUAL \"driving_clean\"" "run excludes the code-identity fields by default (got ${ex0})")
expect("EXISTS \"${WORK}/w-same/run.json\" AND EXISTS \"${WORK}/w-same/comparison.json\"" "run.json and comparison.json written")
expect("NOT EXISTS \"${WORK}/w-same/old/checkout\" AND NOT EXISTS \"${WORK}/w-same/new/checkout\"" "both checkouts removed")
file(READ "${WORK}/w-same/run.json" runjson)
string(FIND "${runjson}" "${WORK}" abs)
jget(argv1 "${runjson}" sides old argv 2)
expect("argv1 STREQUAL \"<checkout>/scripts/experiments/run_experiment.py\"" "runner argv anchored at <checkout> (got ${argv1})")
jget(clock "${runjson}" sides new argv 11)
expect("clock STREQUAL \"--clock\"" "runner gets the fixed clock (got ${clock})")
file(WRITE "${R}/scripts/experiments/behaviour.txt" "2\n")
execute_process(COMMAND ${G} -C "${R}" commit -q -a -m three)
ev(diff equiv run --entry E90 --old-rev HEAD~1 --bin bin --root repo --python "${PYTHON}" --json --out w-diff --inputs dev)
jget(v "${diff_OUT}" result comparison verdict)
jget(p "${diff_OUT}" result comparison first_difference path)
expect("diff_RC EQUAL 0 AND v STREQUAL \"different\" AND p STREQUAL \"$.value\"" "behaviour change: different at $.value (got ${diff_RC} ${v} ${p})")
execute_process(COMMAND ${G} -C "${R}" worktree list OUTPUT_VARIABLE wl)
string(REGEX MATCHALL "\n" nl "${wl}")
list(LENGTH nl n_wt)
expect("n_wt EQUAL 1" "worktrees removed after the runs (got ${n_wt})")
file(STRINGS "${MARKER}" started)
list(LENGTH started n_started)
expect("n_started EQUAL 4" "the stand-in runner started exactly twice per run (got ${n_started})")

list(LENGTH failures n_fail)
if(n_fail GREATER 0)
    string(REPLACE ";" "\n  " shown "${failures}")
    message(FATAL_ERROR "r7_equiv_refuses_registered: ${n_fail} of ${n_checks} checks failed:\n  ${shown}")
endif()
message(STATUS "r7_equiv_refuses_registered: OK (${n_checks} checks)")
