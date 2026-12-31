# MG-4730 evidence.temporary_worktree_songs: the four places in the evidence tools that remove a worktree of their own keep it
# when a song would be lost with it, say so in a result of its own, and otherwise remove it as before.
#
#   cmake -DEXE=<mg_evidence> -DPYTHON=<python> -DROOT=<source root> -DWORK=<empty work folder> -P worktree_songs.cmake
#
# Everything lies in WORK: a made-up repository whose post-checkout hook puts a song that Git ignores into each new worktree
# while the file `plant` exists. The runner is a stand-in and the clean room's run fails at once; nothing real is built.
cmake_minimum_required(VERSION 3.25)
foreach(v EXE PYTHON ROOT WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "temporary_worktree_songs: -D${v} is required")
    endif()
endforeach()
cmake_path(GET EXE PARENT_PATH EXE_DIR)
cmake_path(GET EXE FILENAME EXE_NAME)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/bin")
set(failures "")
set(checks 0)
function(expect condition label)  # a function: a macro would read backslashes in a program's output as escapes
    math(EXPR checks "${checks} + 1")
    set(met FALSE)
    cmake_language(EVAL CODE "if(${condition})\nset(met TRUE)\nendif()")
    if(NOT met)
        string(REPLACE ";" "," shown "${label}")
        list(APPEND failures "${shown}")
    endif()
    set(checks "${checks}" PARENT_SCOPE)
    set(failures "${failures}" PARENT_SCOPE)
endfunction()
function(has var text needle)
    string(FIND "${text}" "${needle}" at)
    if(at EQUAL -1)
        set(${var} FALSE PARENT_SCOPE)
    else()
        set(${var} TRUE PARENT_SCOPE)
    endif()
endfunction()

set(G git -c user.name=fixture -c user.email=fixture@example.invalid -c core.autocrlf=false -c commit.gpgsign=false)
set(R "${WORK}/repo")
file(MAKE_DIRECTORY "${R}")
execute_process(COMMAND ${G} init -q -b main "${R}" COMMAND_ERROR_IS_FATAL ANY)
file(COPY "${ROOT}/cmake/worktree_cleanup.cmake" "${ROOT}/cmake/song_folders.cmake" DESTINATION "${R}/cmake")
file(WRITE "${R}/.gitignore" "out/\n")
file(WRITE "${R}/songs/tracked.mid" "MThd-tracked")
file(WRITE "${R}/tests/fixtures/r6/manifest.json" "{\"run_seeds\": [20261203]}\n")
file(WRITE "${R}/docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json"
     "{\"schema\": \"mg.evidence.sealed_entries/1\", \"reason\": \"holdout_sealed\", \"ids\": [\"E77\"]}\n")
file(WRITE "${R}/docs/lab/engineering/rounds/round6/results/registry.json"
     "{\"entries\": [{\"id\": \"E90\", \"status\": \"run\", \"reason\": null, \"provider_spend_usd\": 0}]}\n")
file(WRITE "${R}/scripts/experiments/run_experiment.py" [=[
"""Stand-in runner (made-up repository only): one song under out/e90/songs, result.json and manifest.json."""
import json, sys
from pathlib import Path
args = sys.argv[1:]
opt = {args[i]: args[i + 1] for i in range(len(args) - 1) if args[i].startswith("--")}
songs = Path(opt["--root"]) / "out/e90/songs"
songs.mkdir(parents=True, exist_ok=True)
(songs / "made.mid").write_bytes(b"MThd-made")
out = Path(opt["--out"])
out.mkdir(parents=True, exist_ok=True)
(out / "result.json").write_text(json.dumps({"outcome": "support", "entry": args[0]}) + "\n", encoding="utf-8")
(out / "manifest.json").write_text(json.dumps({"exit_code": 0, "outcome": "support", "started_utc": opt["--clock"],
                                               "songs": {"folder": "out/e90/songs"}}) + "\n", encoding="utf-8")
]=])
execute_process(COMMAND ${G} -C "${R}" add -A COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND ${G} -C "${R}" commit -q -m one COMMAND_ERROR_IS_FATAL ANY)
file(WRITE "${R}/.git/hooks/post-checkout"
     "#!/bin/sh\nif [ -f '${WORK}/plant' ]; then mkdir -p out/hand && printf MThd-hand > out/hand/new.mid; fi\nexit 0\n")
if(NOT CMAKE_HOST_WIN32)
    file(CHMOD "${R}/.git/hooks/post-checkout" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
endif()

function(worktrees out)
    execute_process(COMMAND ${G} -C "${R}" worktree list --porcelain OUTPUT_VARIABLE text)
    string(REGEX MATCHALL "(^|\n)worktree " all "${text}")
    list(LENGTH all n)
    math(EXPR n "${n} - 1")
    set(${out} "${n}" PARENT_SCOPE)
endfunction()
# Takes kept worktrees away again; they're this test's own.
function(take_away)
    file(GLOB_RECURSE found LIST_DIRECTORIES false "${WORK}/new.mid")  # in any folder below; a pattern with */ finds none
    list(FILTER found INCLUDE REGEX "/out/hand/new\\.mid$")
    foreach(f IN LISTS found)
        string(REGEX REPLACE "/out/hand/new\\.mid$" "" top "${f}")
        file(REMOVE_RECURSE "${top}")
    endforeach()
    execute_process(COMMAND ${G} -C "${R}" worktree prune)
endfunction()
set(song "MISSING out/hand/new.mid absent")

# --- 1. mg_evidence cleanroom ----------------------------------------------------------------------------------------
file(WRITE "${WORK}/reference.zip" "no bundle is ever read: the run before the comparison fails")
foreach(kind clean song)
    if(kind STREQUAL "song")
        file(WRITE "${WORK}/plant" "")
    endif()
    execute_process(COMMAND "${EXE}" cleanroom --root "${R}" --reference "${WORK}/reference.zip" --commit HEAD
                            --dev-bin "${WORK}/bin" --report-dir "${WORK}/report-${kind}"
        RESULT_VARIABLE rc_${kind} OUTPUT_VARIABLE out ERROR_VARIABLE err_${kind} WORKING_DIRECTORY "${WORK}")
    set(doc_${kind} "{}")
    if(EXISTS "${WORK}/report-${kind}/cleanroom-report.json")
        file(READ "${WORK}/report-${kind}/cleanroom-report.json" doc_${kind})
        file(READ "${WORK}/report-${kind}/cleanroom-report.md" md_${kind})
    endif()
    foreach(key failed_step worktree_removed worktree_kept outcome)
        string(JSON ${key}_${kind} ERROR_VARIABLE e GET "${doc_${kind}}" ${key})
    endforeach()
    string(JSON same_${kind} ERROR_VARIABLE e GET "${doc_${kind}}" main_checkout unchanged)
    worktrees(n_${kind})
endforeach()
expect("worktree_removed_clean STREQUAL \"ON\" AND n_clean EQUAL 0" "clean room without a song: removed as before (${worktree_removed_clean}, ${n_clean} left)")
expect("worktree_kept_clean MATCHES NOTFOUND" "clean room without a song: no worktree_kept in the report")
expect("worktree_removed_song STREQUAL \"OFF\" AND n_song EQUAL 1" "clean room with a song: kept (${worktree_removed_song}, ${n_song} left)")
has(ok "${worktree_kept_song}" "${song}")
expect("ok" "clean room with a song: the report names it (${worktree_kept_song})")
has(ok "${md_song}" "- Worktree kept: ${song}")
expect("ok" "clean room with a song: the readable report names it")
has(ok "${err_song}" "worktree kept: ")
expect("ok" "clean room with a song: said on standard error (${err_song})")
expect("failed_step_song STREQUAL \"run_all\" AND failed_step_song STREQUAL failed_step_clean AND outcome_song STREQUAL outcome_clean AND rc_song STREQUAL rc_clean"
       "clean room: a refusal is no failed step (${failed_step_song}, ${failed_step_clean}, ${outcome_song}, ${rc_song}, ${rc_clean})")
expect("same_song STREQUAL \"ON\" AND same_clean STREQUAL \"ON\"" "clean room: the kept worktree is no change of the main checkout")
file(GLOB songs "${R}/out/*/*/src/out/hand/new.mid")
list(LENGTH songs n)
expect("n EQUAL 1" "clean room with a song: the song is still there (${n})")
take_away()
file(REMOVE "${WORK}/plant")

# Without mg_repo_check beside it nobody can tell, so the worktree stays, also without a song.
file(GLOB helpers "${EXE}" "${EXE_DIR}/mg_evidence_poll*" "${EXE_DIR}/*.dll")
file(COPY ${helpers} DESTINATION "${WORK}/alone-tool")
execute_process(COMMAND "${WORK}/alone-tool/${EXE_NAME}" cleanroom --root "${R}" --reference "${WORK}/reference.zip" --commit HEAD
                        --dev-bin "${WORK}/bin" --report-dir "${WORK}/report-alone"
    OUTPUT_QUIET ERROR_VARIABLE err WORKING_DIRECTORY "${WORK}")
worktrees(n)
has(ok "${err}" "REFUSED check_failed (mg_repo_check is missing beside mg_evidence)")
expect("ok AND n EQUAL 1" "clean room without mg_repo_check: kept and said (${n} left: ${err})")
file(GLOB left LIST_DIRECTORIES true "${R}/out/cleanroom/*/src")
if(left)
    file(REMOVE_RECURSE ${left})
endif()
execute_process(COMMAND ${G} -C "${R}" worktree prune)

# --- 2. mg_evidence equiv run ----------------------------------------------------------------------------------------
foreach(kind clean song)
    if(kind STREQUAL "song")
        file(WRITE "${WORK}/plant" "")
    endif()
    execute_process(COMMAND "${EXE}" equiv run --entry E90 --old-rev HEAD --bin "${WORK}/bin" --root "${R}" --python "${PYTHON}"
                            --json --out "${WORK}/equiv-${kind}" --inputs dev
        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err WORKING_DIRECTORY "${WORK}")
    set(doc "{}")
    if(EXISTS "${WORK}/equiv-${kind}/run.json")
        file(READ "${WORK}/equiv-${kind}/run.json" doc)
    endif()
    string(JSON verdict ERROR_VARIABLE e GET "${doc}" comparison verdict)
    expect("rc EQUAL 0 AND verdict STREQUAL \"identical\"" "equiv run, ${kind}: the result stays (${rc} ${verdict}: ${out}${err})")
    expect("EXISTS \"${WORK}/equiv-${kind}/old/run/songs/made.mid\" AND EXISTS \"${WORK}/equiv-${kind}/new/run/songs/made.mid\""
           "equiv run, ${kind}: the songs of the run are in the run folders")
    string(JSON kept ERROR_VARIABLE e GET "${doc}" worktrees_kept)
    worktrees(n)
    if(kind STREQUAL "clean")
        expect("n EQUAL 0 AND kept MATCHES NOTFOUND" "equiv run without a song: both removed (${n} left, ${kept})")
    else()
        string(JSON sides ERROR_VARIABLE e LENGTH "${doc}" worktrees_kept)
        has(ok "${kept}" "${song}")
        expect("n EQUAL 2 AND ok AND sides EQUAL 2" "equiv run with a song: both kept and named (${n} left, ${kept})")
        expect("EXISTS \"${WORK}/equiv-song/old/checkout/out/hand/new.mid\"" "equiv run with a song: the song is still there")
        has(ok "${err}" "worktree kept: ")
        expect("ok" "equiv run with a song: said on standard error (${err})")
    endif()
endforeach()
take_away()
# A run that breaks off: the destructor asks too.
execute_process(COMMAND "${EXE}" equiv run --entry E90 --old-rev HEAD --bin "${WORK}/bin" --root "${R}"
                        --python "${WORK}/no-such-program" --json --out "${WORK}/equiv-broken" --inputs dev
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err WORKING_DIRECTORY "${WORK}")
expect("EXISTS \"${WORK}/equiv-broken/old/checkout/out/hand/new.mid\"" "equiv run that breaks off: the song is still there")
take_away()

# --- 3. and 4. the two places in Python ------------------------------------------------------------------------------
file(WRITE "${WORK}/places.py" [=[
"""freeze_build and E26's arm B on the made-up repository; prints one line of JSON."""
import json, subprocess, sys, time, types
from pathlib import Path
source, repo, work, name = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]), sys.argv[4]
sys.path[:0] = [str(source / "scripts/experiments"), str(source / "scripts/experiments/e26")]
import evidence
import analysis
head = subprocess.run(["git", "-C", str(repo), "rev-parse", "HEAD"], capture_output=True, text=True, check=True).stdout.strip()
naps = []
own_time = types.ModuleType("time")   # only evidence.py's own sleep is counted, not the one Python waits with
own_time.__dict__.update(vars(time))
own_time.sleep = naps.append
evidence.time = own_time
out = {"freeze": evidence.freeze_build(repo, head, work / f"freeze-{name}", []), "naps": len(naps)}
# A program that closes its output and ends a little later: on Linux and macOS Python itself sleeps while it waits for the end.
# Those naps are not freeze_build's.
subprocess.run([sys.executable, "-c", "import os, time; os.close(1); os.close(2); time.sleep(0.2)"], capture_output=True, timeout=60)
out["late"] = len(naps) - out["naps"]
ctx = types.SimpleNamespace(root=repo.resolve(), check=lambda *a, **k: None)
k = {"ARM_TIMEOUT": 600}
evidence.cleanroom_build = lambda src, root, work, steps: None   # nothing is built here
arm = analysis.run_arm(ctx, k, "B", (work / f"e26-{name}").resolve(), work / "bin-root", head)
out["arm"] = {x: arm.get(x) for x in ("steps", "failed_step", "worktree_kept", "main_checkout_unchanged")}
if name == "song":   # a second run must not delete what the first had to keep
    keep = repo / "out/e26/B/src/out/hand"
    keep.mkdir(parents=True)
    (keep / "new.mid").write_bytes(b"MThd-hand")
    build = repo / evidence.EVIDENCE_BUILD
    build.parent.mkdir(parents=True, exist_ok=True)
    build.write_text(json.dumps({"source_commit": head}), encoding="utf-8")
    ctx.mode, ctx.bin_dirs = "registered", {"release": work / "bin-root/release"}
    ctx.entry_constants = lambda entry: dict(k, ARMS=[])
    try:
        analysis.analyze(ctx)
        out["again"] = "ran"
    except Exception as e:
        out["again"] = str(e)
    out["again_kept"] = (keep / "new.mid").is_file()
print(json.dumps(out))
]=])
set(ENV{MG_EVIDENCE} "${EXE}")
file(REMOVE "${WORK}/plant")
foreach(kind clean song unchecked)
    if(kind STREQUAL "song")
        file(WRITE "${WORK}/plant" "")
    elseif(kind STREQUAL "unchecked")  # the program for the check is missing: that keeps a worktree too
        file(REMOVE "${WORK}/plant")
        file(WRITE "${WORK}/alone/mg_evidence" "")
        set(ENV{MG_EVIDENCE} "${WORK}/alone/mg_evidence")
    endif()
    execute_process(COMMAND "${PYTHON}" -I "${WORK}/places.py" "${ROOT}" "${R}" "${WORK}" ${kind}
        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err WORKING_DIRECTORY "${WORK}")
    expect("rc EQUAL 0" "python places, ${kind}: ran (${err})")
    foreach(key "outcome;freeze;outcome" "fkept;freeze;worktree_kept" "naps;naps" "late;late" "akept;arm;worktree_kept"
                "afailed;arm;failed_step" "asame;arm;main_checkout_unchanged" "asteps;arm;steps" "again;again" "againkept;again_kept")
        list(POP_FRONT key var)
        string(JSON ${var} ERROR_VARIABLE e GET "${out}" ${key})
    endforeach()
    expect("outcome STREQUAL \"built\" AND naps EQUAL 0" "freeze_build, ${kind}: still built, no second try (${outcome}, ${naps})")
    expect("late EQUAL 0" "places.py, ${kind}: Python's own waiting for a program isn't counted as a second try (${late})")
    expect("asame STREQUAL \"ON\"" "E26 arm B, ${kind}: the main checkout is unchanged")
    if(kind STREQUAL "clean")
        expect("fkept MATCHES NOTFOUND AND NOT EXISTS \"${WORK}/freeze-clean/src\"" "freeze_build without a song: removed (${fkept})")
        has(ok "${asteps}" "worktree_remove")
        expect("ok AND NOT EXISTS \"${WORK}/e26-clean/B/src\" AND akept STREQUAL \"\"" "E26 without a song: removed, as a step (${asteps})")
        set(afailed_clean "${afailed}")
    else()
        set(needle "${song}")
        if(kind STREQUAL "unchecked")
            set(needle "REFUSED check_failed (")
        endif()
        has(ok "${fkept}" "${needle}")
        expect("ok AND EXISTS \"${WORK}/freeze-${kind}/src/.git\"" "freeze_build, ${kind}: kept and named (${fkept})")
        has(ok "${akept}" "${needle}")
        expect("ok AND EXISTS \"${WORK}/e26-${kind}/B/src/.git\" AND afailed STREQUAL afailed_clean" "E26, ${kind}: kept and named, no failed step (${akept}, ${afailed})")
        has(ok "${err}" "worktree kept: ")
        expect("ok" "python places, ${kind}: said on standard error")
    endif()
    if(kind STREQUAL "song")
        expect("againkept STREQUAL \"ON\" AND again MATCHES \"nothing was run\"" "E26 again: the kept worktree isn't cleared (${again})")
        file(REMOVE_RECURSE "${R}/out/e26")
    endif()
endforeach()

file(REMOVE_RECURSE "${WORK}")
if(failures)
    string(REPLACE ";" "\n  " text "${failures}")
    message(FATAL_ERROR "temporary_worktree_songs: FAILED\n  ${text}")
endif()
message("temporary_worktree_songs: OK (${checks} checks)")
