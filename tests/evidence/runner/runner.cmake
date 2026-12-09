# MG-915 runner checks of mg_evidence against run_experiment.py and evidence.py, on planted inputs only.
#
#   preflight   `mg_evidence preflight` on copies of the planted dev repository (tests/evidence/runner/plant/repo),
#               each a fresh git repository committed with fixed names and dates; registered-mode cases use a temporary
#               --bin-root below WORK holding the stand-in CLI and a planted version.json (research checklist 5.1:
#               a temporary root from D/S inputs, outputs inside it, never out/, the evidence-build bin root or the
#               holdout). The oracle runs run_experiment.py on its own copy and rebuilds the report from the run folder.
#   result      `mg_evidence result check` on results/*.json (<name>__<entry>[__c<counts>].json) and
#               `mg_evidence result wording` on md/*.md against validate(), the cluster-count gate and evidence.py.
#   deviations  `mg_evidence deviations` / `deviation-summary` on runs/* (declarations in the planted repository).
#
#   MODE pinned (default; evidence.r7_preflight and evidence.r7_result_check, no Python): records equal expected/.
#   MODE live (governance.r7_runner_parity): the oracle runs on its own copies; UPDATE=ON rewrites expected/.
#
# `cmake -P` with -DEXE -DSTANDIN -DSRC -DCASES=<preflight,result,deviations> -DWORK -DGIT [-DMODE -DPYTHON -DREPO
# -DUPDATE]. Writes only below WORK; the run_experiment.py oracle writes its run folders inside its own planted copy.
cmake_minimum_required(VERSION 3.25)
foreach(v EXE STANDIN SRC CASES WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "r7_runner: -D${v} is required")
    endif()
endforeach()
if(NOT GIT)
    find_program(GIT git REQUIRED)
endif()
if(NOT DEFINED MODE)
    set(MODE pinned)
endif()
if(MODE STREQUAL "live")
    foreach(v PYTHON REPO)
        if(NOT DEFINED ${v})
            message(FATAL_ERROR "r7_runner: -D${v} is required in live mode")
        endif()
    endforeach()
    set(TAG r7_runner_parity)
else()
    set(TAG r7_runner)
endif()
string(REPLACE "," ";" CASES "${CASES}")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(PLANT "${SRC}/plant")
set(EXP "docs/lab/round6/experiments-r6.md")
set(SCRIPTS "${REPO}/scripts/experiments")
# MG-963: the Python runner of the parity cases is the pre-MG-963 run_experiment.py of the evidence.r7_oracle_runner
# export (the repository's runner forwards to mg_evidence); evidence.py stays the repository's (MG-964).
if(DEFINED ORACLE AND NOT ORACLE STREQUAL "")
    set(RUNNER_SCRIPTS "${ORACLE}/scripts/experiments")
else()
    set(RUNNER_SCRIPTS "${SCRIPTS}")
endif()
get_filename_component(_standin_ext "${STANDIN}" EXT)
set(CLI_NAME "midigenesis_studio_core${_standin_ext}")
set(CLOCK "2026-12-07T00:00:00Z")
set(failures "")
set(n_cases 0)

# ---- oracle helpers (live mode; written into WORK, run with python -I) ----
file(WRITE "${WORK}/preflight_report.py" [=[
"""Rebuild the mg_evidence preflight report from a run_experiment.py run folder (MG-915 oracle)."""
import json, sys
from pathlib import Path
run, eid = Path(sys.argv[1]), sys.argv[2]
man = json.loads((run / "manifest.json").read_text(encoding="utf-8"))
res = json.loads((run / "result.json").read_text(encoding="utf-8"))
checks = man["checks"]
refused = bool(checks) and checks[-1]["status"] == "fail"
devs = []
for line in (run / "deviations.md").read_text(encoding="utf-8").split("\n")[2:]:
    if not line.startswith("- "):
        break
    devs.append(line[2:])
rep = {"schema": "mg.evidence.preflight/1", "entry": eid, "mode": man["mode"], "steps": checks,
       "outcome": "refused" if refused else "pass",
       "refusal": {"code": res["reason"].split(": ")[0], "reason": res["reason"]} if refused else None,
       "deviations": devs, "provenance": man["configurations"], "method_gate": man["method_gate"],
       "methods_refused": man["methods_refused"], "fallback_used": man["fallback_used"]}
print(json.dumps(rep, indent=2, sort_keys=True))
sys.exit(7 if refused else 0)
]=])
file(WRITE "${WORK}/result_check.py" [=[
"""validate() and the cluster-count gate of run_experiment.py for one planted result (MG-915 oracle)."""
import json, sys, types
from pathlib import Path
sys.path.insert(0, sys.argv[1])
import freeze  # noqa: E402
import run_experiment as rx  # noqa: E402
import stats  # noqa: E402
root, eid = Path(sys.argv[2]), sys.argv[4]
res = json.loads(Path(sys.argv[3]).read_text(encoding="utf-8"))
e = freeze.load(root)[0][eid]
stats.CLUSTER_BOOTSTRAPS = [int(x) for x in (sys.argv[5] if len(sys.argv) > 5 else "").split(",") if x]
fake = types.SimpleNamespace(method_gate="checked" if e.confirmatory else "skipped", root=root, deviations=[],
                             passed=lambda *a: None, step=lambda *a: None,
                             ctx=types.SimpleNamespace(cluster_bootstraps=[]))  # MG-934 ctx.evidence counts: none here, all via stats
cluster = rx.Run.check_cluster_counts(fake)
problems = rx.validate(res, e, freeze.read_registry(root))
print(json.dumps({"schema": "mg.evidence.result_check/1", "entry": eid,
                  "outcome": "valid" if not problems and not cluster else "invalid", "problems": problems,
                  "cluster_reason": cluster}, indent=2, sort_keys=True))
]=])

# ---- planting ----
function(git_env out)
    set(${out} ${CMAKE_COMMAND} -E env GIT_AUTHOR_NAME=planted GIT_AUTHOR_EMAIL=planted@example.invalid
        GIT_COMMITTER_NAME=planted GIT_COMMITTER_EMAIL=planted@example.invalid GIT_AUTHOR_DATE=2026-12-01T00:00:00Z
        GIT_COMMITTER_DATE=2026-12-01T00:00:00Z PARENT_SCOPE)
endfunction()
function(git_commit root)
    git_env(env)
    execute_process(COMMAND ${env} "${GIT}" init -q "${root}" RESULT_VARIABLE r1 OUTPUT_QUIET ERROR_QUIET)
    execute_process(COMMAND "${GIT}" -C "${root}" config core.autocrlf false OUTPUT_QUIET ERROR_QUIET)
    execute_process(COMMAND "${GIT}" -C "${root}" add -A RESULT_VARIABLE r2 OUTPUT_QUIET ERROR_QUIET)
    execute_process(COMMAND ${env} "${GIT}" -C "${root}" commit -q -m planted RESULT_VARIABLE r3 OUTPUT_QUIET ERROR_QUIET)
    if(NOT r1 EQUAL 0 OR NOT r2 EQUAL 0 OR NOT r3 EQUAL 0)
        message(FATAL_ERROR "r7_runner: git setup failed in ${root} (${r1} ${r2} ${r3})")
    endif()
endfunction()
function(edit_replace path from to)
    file(READ "${path}" t)
    string(FIND "${t}" "${from}" at)
    if(at LESS 0)
        message(FATAL_ERROR "r7_runner: '${from}' not in ${path}")
    endif()
    string(REPLACE "${from}" "${to}" t "${t}")
    file(WRITE "${path}" "${t}")
endfunction()
# make_bin(<dir> <configs...>): stand-in CLI and the planted version.json in <dir>/<cfg>/ (cfg "." = flat)
function(make_bin dir)
    foreach(cfg IN LISTS ARGN)
        file(MAKE_DIRECTORY "${dir}/${cfg}")
        file(COPY_FILE "${STANDIN}" "${dir}/${cfg}/${CLI_NAME}")
        file(COPY_FILE "${PLANT}/version.json" "${dir}/${cfg}/version.json")
        if(cfg STREQUAL "release")  # MG-769 amendment 001 (FZ-01 F3): the frozen folder holds the tool and its poller
            get_filename_component(_tool_dir "${EXE}" DIRECTORY)
            file(COPY_FILE "${EXE}" "${dir}/release/mg_evidence${_standin_ext}")
            file(COPY_FILE "${_tool_dir}/mg_evidence_poll${_standin_ext}" "${dir}/release/mg_evidence_poll${_standin_ext}")
        endif()
    endforeach()
endfunction()

# plant_analysis(<root>): the planted analysis modules of E01-E03 (written here, not committed as .py files: the
# no-python-tooling rule keeps Python out of tests/; same bytes for every entry)
function(plant_analysis root)
    foreach(e e01 e02 e03)
        file(CONFIGURE OUTPUT "${root}/scripts/experiments/${e}/analysis.py" CONTENT "\"\"\"Planted analysis (MG-915 runner tests): no product call.\"\"\"\n\n\ndef analyze(ctx):\n    return {\"outcome\": \"not_run\", \"reason\": \"planted analysis (preflight test)\"}\n" @ONLY NEWLINE_STYLE UNIX)
    endforeach()
endfunction()

# plant_preflight(<case> <root> <bin> <args-var>): one case; sets the argument list in the caller
function(plant_preflight case root bin argsvar)
    file(REMOVE_RECURSE "${root}" "${bin}")
    file(COPY "${PLANT}/repo/" DESTINATION "${root}")
    plant_analysis("${root}")
    set(args "")
    set(dirty FALSE)
    if(case STREQUAL "p_dry_census")
        set(args --entry e01)
    elseif(case STREQUAL "p_dry_devbin")
        make_bin("${bin}" .)
        set(args --entry E01 --dev-bin "${bin}")
    elseif(case STREQUAL "p_freeze_byte")
        edit_replace("${root}/${EXP}" "**Planted census**" "**Planted censuz**")
        set(args --entry E01)
    elseif(case STREQUAL "p_registry_edit")
        edit_replace("${root}/scripts/experiments/multiplicity_registry.json" "\"q\": 0.05" "\"q\": 0.5")
        set(args --entry E01)
    elseif(case STREQUAL "p_analysis_missing")
        file(REMOVE "${root}/scripts/experiments/e01/analysis.py")
        set(args --entry E01)
    elseif(case STREQUAL "p_method_refused")
        set(args --entry E02)
    elseif(case STREQUAL "p_fallback")
        set(args --entry E02 --use-fallback)
    elseif(case STREQUAL "p_fallback_unvalidated")
        set(args --entry E03 --use-fallback)
        edit_replace("${root}/scripts/experiments/validated_methods.json" "\"m_ok\": {\n      \"status\": \"validated\"" "\"m_ok\": {\n      \"status\": \"pending\"")
        edit_replace("${root}/scripts/experiments/validated_methods.json" "\"sign_test\": {\n      \"status\": \"validated\"" "\"sign_test\": {\n      \"status\": \"retired\"")
    elseif(case STREQUAL "p_mock")
        make_bin("${bin}" release)
        set(args --entry E03 --bin-root "${bin}" --mock)
    elseif(case STREQUAL "p_registered_pass")
        make_bin("${bin}" release)
        set(args --entry E03 --bin-root "${bin}")
    elseif(case STREQUAL "p_rules")
        file(APPEND "${root}/docs/lab/engineering/rounds/round6/claim-table-rules.md" "A second rule.\n")
        make_bin("${bin}" release)
        set(args --entry E03 --bin-root "${bin}")
    elseif(case STREQUAL "p_record_missing")
        file(REMOVE "${root}/docs/lab/engineering/rounds/round6/evidence-build.json")
        make_bin("${bin}" release)
        set(args --entry E03 --bin-root "${bin}")
    elseif(case STREQUAL "p_version_mismatch")
        make_bin("${bin}" release)
        edit_replace("${bin}/release/version.json" "MSVC 19.50 (planted)" "MSVC 19.44 (planted)")
        set(args --entry E03 --bin-root "${bin}")
    elseif(case STREQUAL "p_not_json")
        make_bin("${bin}" release)
        file(WRITE "${bin}/release/version.json" "not json\n")
        set(args --entry E03 --bin-root "${bin}")
    elseif(case STREQUAL "p_cli_missing")
        file(MAKE_DIRECTORY "${bin}/release")
        set(args --entry E03 --bin-root "${bin}")
    elseif(case STREQUAL "p_cfg_missing")
        make_bin("${bin}" release)
        set(args --entry E01 --bin-root "${bin}")
    elseif(case STREQUAL "p_two_cfgs")
        make_bin("${bin}" release core-release)
        set(args --entry E01 --bin-root "${bin}")
    elseif(case STREQUAL "p_fixture")
        edit_replace("${root}/tests/fixtures/r6/manifest.json" "1111111111" "2222222222")
        make_bin("${bin}" release)
        set(args --entry E03 --bin-root "${bin}")
    elseif(case STREQUAL "p_dirty")
        make_bin("${bin}" release)
        set(args --entry E03 --bin-root "${bin}")
        set(dirty TRUE)
    else()
        message(FATAL_ERROR "r7_runner: unknown case ${case}")
    endif()
    git_commit("${root}")
    # MG-769 amendment 001 (FZ-01 F3): the record on disk names this case's frozen folder. The planted commit stays the
    # pinned tree (the .cpp and .py sides differ in that path only), so the record is marked skip-worktree and git
    # status stays clean; both runners read the record from disk.
    set(_rec "${root}/docs/lab/engineering/rounds/round6/evidence-build.json")
    if(args MATCHES "--bin-root" AND EXISTS "${_rec}")
        file(READ "${_rec}" _t)
        string(JSON _t SET "${_t}" bin_root "\"${bin}\"")
        file(WRITE "${_rec}" "${_t}\n")
        execute_process(COMMAND "${GIT}" -C "${root}" update-index --skip-worktree
                                "docs/lab/engineering/rounds/round6/evidence-build.json" RESULT_VARIABLE _sw OUTPUT_QUIET ERROR_QUIET)
        if(NOT _sw EQUAL 0)
            message(FATAL_ERROR "r7_runner: skip-worktree failed in ${root}")
        endif()
    endif()
    if(dirty)
        file(WRITE "${root}/untracked.txt" "planted\n")
    endif()
    set(${argsvar} "${args}" PARENT_SCOPE)
endfunction()

function(normalise var)  # binary hashes vary per build; paths below WORK and SRC vary per tree
    set(t "${${var}}")
    string(REPLACE "\r\n" "\n" t "${t}")
    string(REGEX REPLACE "\"binary_sha256_informational\": \"[0-9a-f]*\"" "\"binary_sha256_informational\": \"<sha>\"" t "${t}")
    file(TO_NATIVE_PATH "${SRC}" nsrc)
    string(REPLACE "${nsrc}" "<SRC>" t "${t}")
    string(REPLACE "${SRC}" "<SRC>" t "${t}")
    string(REPLACE [[<SRC>\md\]] "<SRC>/md/" t "${t}")  # Windows prints native separators
    set(${var} "${t}" PARENT_SCOPE)
endfunction()

function(compare case cpp pyrec)
    set(f "${failures}")
    if(MODE STREQUAL "live")
        if(UPDATE)
            file(WRITE "${SRC}/expected/${case}.txt" "${pyrec}")
        endif()
        set(want "${pyrec}")
    elseif(EXISTS "${SRC}/expected/${case}.txt")
        file(READ "${SRC}/expected/${case}.txt" want)
    else()
        set(want "<no pinned expectation>")
    endif()
    if(NOT cpp STREQUAL want)
        file(WRITE "${WORK}/${case}.cpp.txt" "${cpp}")
        file(WRITE "${WORK}/${case}.want.txt" "${want}")
        list(APPEND f "${case}: record differs (see ${case}.cpp.txt / .want.txt)")
        message(STATUS "FAIL: ${case}")
    endif()
    set(failures "${f}" PARENT_SCOPE)
endfunction()

# ---- preflight ----
if("preflight" IN_LIST CASES)
    foreach(case p_dry_census p_dry_devbin p_freeze_byte p_registry_edit p_analysis_missing p_method_refused p_fallback
                 p_fallback_unvalidated p_mock p_registered_pass p_rules p_record_missing p_version_mismatch p_not_json
                 p_cli_missing p_cfg_missing p_two_cfgs p_fixture p_dirty)
        plant_preflight(${case} "${WORK}/${case}.cpp" "${WORK}/${case}.cpp.bin" args)
        set(tool "${EXE}")  # a registered preflight runs the frozen folder's copy (MG-769 amendment 001, FZ-01 F3)
        if(EXISTS "${WORK}/${case}.cpp.bin/release/mg_evidence${_standin_ext}")
            set(tool "${WORK}/${case}.cpp.bin/release/mg_evidence${_standin_ext}")
        endif()
        execute_process(COMMAND "${tool}" preflight --root "${WORK}/${case}.cpp" ${args} RESULT_VARIABLE rc OUTPUT_VARIABLE so
                        ERROR_VARIABLE se)
        set(cpp "exit=${rc}\n${so}${se}")
        normalise(cpp)
        set(pyrec "")
        if(MODE STREQUAL "live")
            plant_preflight(${case} "${WORK}/${case}.py" "${WORK}/${case}.py.bin" args)
            string(REPLACE "--entry;" "" pargs "${args}")
            execute_process(COMMAND "${PYTHON}" -I "${RUNNER_SCRIPTS}/run_experiment.py" ${pargs} --root "${WORK}/${case}.py"
                                    --clock "${CLOCK}" RESULT_VARIABLE prc OUTPUT_VARIABLE pso ERROR_VARIABLE pse)
            list(GET args 1 eid)
            string(TOUPPER "${eid}" eid)
            string(SUBSTRING "${eid}" 1 -1 num)
            if(num MATCHES "^[0-9]$")
                set(num "0${num}")
            endif()
            if(args MATCHES "--bin-root" AND NOT args MATCHES "--mock")
                set(rundir "${WORK}/${case}.py/docs/lab/engineering/rounds/round6/results/E-${num}")
            else()
                set(rundir "${WORK}/${case}.py/out/r6-dry/E-${num}")
            endif()
            execute_process(COMMAND "${PYTHON}" -I "${WORK}/preflight_report.py" "${rundir}" "${eid}" RESULT_VARIABLE orc
                            OUTPUT_VARIABLE oso ERROR_VARIABLE ose)
            set(pyrec "exit=${orc}\n${oso}${ose}")
            normalise(pyrec)
        endif()
        compare(${case} "${cpp}" "${pyrec}")
        math(EXPR n_cases "${n_cases} + 1")
    endforeach()
    # usage: --bin-root and --dev-bin together, a malformed id, an unknown entry
    foreach(bad "--entry;E1x" "--entry;E99" "--entry;E01;--bin-root;x;--dev-bin;y")
        execute_process(COMMAND "${EXE}" preflight --root "${PLANT}/repo" ${bad} RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
        if(NOT rc EQUAL 2)
            list(APPEND failures "preflight usage ${bad}: exit ${rc}, want 2")
        endif()
    endforeach()
endif()

# ---- result check and wording ----
if("result" IN_LIST CASES)
    file(GLOB results RELATIVE "${SRC}/results" "${SRC}/results/*.json")
    list(SORT results)
    foreach(r IN LISTS results)
        if(NOT r MATCHES "^(.+)__(E[0-9]+)(__c([0-9-]+))?\\.json$")
            message(FATAL_ERROR "r7_runner: bad result name ${r}")
        endif()
        set(name "${CMAKE_MATCH_1}")
        set(eid "${CMAKE_MATCH_2}")
        string(REPLACE "-" "," counts "${CMAKE_MATCH_4}")
        set(cl "")
        if(counts)
            set(cl --clusters "${counts}")
        endif()
        execute_process(COMMAND "${EXE}" result check --root "${PLANT}/repo" --entry ${eid} --result "${SRC}/results/${r}" ${cl}
                        RESULT_VARIABLE rc OUTPUT_VARIABLE so ERROR_VARIABLE se)
        set(cpp "exit=${rc}\n${so}${se}")
        normalise(cpp)
        set(pyrec "")
        if(MODE STREQUAL "live")
            execute_process(COMMAND "${PYTHON}" -I "${WORK}/result_check.py" "${RUNNER_SCRIPTS}" "${PLANT}/repo" "${SRC}/results/${r}"
                                    ${eid} ${counts} RESULT_VARIABLE prc OUTPUT_VARIABLE pso ERROR_VARIABLE pse)
            set(pyrec "exit=${prc}\n${pso}${pse}")
            normalise(pyrec)
        endif()
        compare("result_${name}" "${cpp}" "${pyrec}")
        math(EXPR n_cases "${n_cases} + 1")
    endforeach()
    file(GLOB mds RELATIVE "${SRC}/md" "${SRC}/md/*.md")
    list(SORT mds)
    set(all "")
    foreach(m IN LISTS mds)
        list(APPEND all "${SRC}/md/${m}")
    endforeach()
    foreach(group "all" "clean" "missing")
        if(group STREQUAL "all")
            set(files ${all})
        elseif(group STREQUAL "clean")
            set(files "${SRC}/md/clean.md")
        else()
            set(files "${SRC}/md/clean.md" "${SRC}/md/absent.md")
        endif()
        execute_process(COMMAND "${EXE}" result wording ${files} --root "${PLANT}/repo" RESULT_VARIABLE rc OUTPUT_VARIABLE so)
        set(cpp "exit=${rc}\n${so}")
        normalise(cpp)
        set(pyrec "")
        if(MODE STREQUAL "live")
            execute_process(COMMAND "${PYTHON}" -I "${SCRIPTS}/evidence.py" wording ${files} RESULT_VARIABLE prc OUTPUT_VARIABLE pso)
            set(pyrec "exit=${prc}\n${pso}")
            normalise(pyrec)
        endif()
        compare("wording_${group}" "${cpp}" "${pyrec}")
        math(EXPR n_cases "${n_cases} + 1")
    endforeach()
endif()

# ---- deviations ----
if("deviations" IN_LIST CASES)
    foreach(side cpp py)
        if(side STREQUAL "py" AND NOT MODE STREQUAL "live")
            break()
        endif()
        file(COPY "${PLANT}/repo/" DESTINATION "${WORK}/dev.${side}")
        plant_analysis("${WORK}/dev.${side}")
        git_commit("${WORK}/dev.${side}")
        file(COPY "${SRC}/runs/" DESTINATION "${WORK}/runs.${side}")
    endforeach()
    macro(both label)  # both(<label> <args...>): mg_evidence and run_experiment.py with the same arguments
        execute_process(COMMAND "${EXE}" ${ARGN} --root "${WORK}/dev.cpp" RESULT_VARIABLE rc OUTPUT_VARIABLE so ERROR_VARIABLE se)
        set(cpp "exit=${rc}\n${so}")
        normalise(cpp)
        set(pyrec "")
        if(MODE STREQUAL "live")
            string(REPLACE "runs.cpp" "runs.py" _pargs "${ARGN}")
            execute_process(COMMAND "${PYTHON}" -I "${RUNNER_SCRIPTS}/run_experiment.py" ${_pargs} --root "${WORK}/dev.py"
                            RESULT_VARIABLE prc OUTPUT_VARIABLE pso ERROR_VARIABLE pse)
            set(pyrec "exit=${prc}\n${pso}")
            normalise(pyrec)
        endif()
        compare("${label}" "${cpp}" "${pyrec}")
        math(EXPR n_cases "${n_cases} + 1")
    endmacro()
    foreach(run d_clean d_mixed d_refused d_missing d_undeclared d_early d_nomanifest)
        both("dev_${run}" deviations "${WORK}/runs.cpp/${run}")
    endforeach()
    both("dev_summary" deviation-summary "${WORK}/runs.cpp/d_clean" "${WORK}/runs.cpp/d_mixed" "${WORK}/runs.cpp/d_refused"
         "${WORK}/runs.cpp/d_missing" "${WORK}/runs.cpp/d_undeclared" "${WORK}/runs.cpp/d_early")
    foreach(run d_mixed d_clean)
        both("dev_write_${run}" deviations "${WORK}/runs.cpp/${run}" --write)
        file(READ "${WORK}/runs.cpp/${run}/deviations.md" cpp)
        set(pyrec "")
        if(MODE STREQUAL "live")
            file(READ "${WORK}/runs.py/${run}/deviations.md" pyrec)
        endif()
        compare("dev_written_${run}" "${cpp}" "${pyrec}")
    endforeach()
endif()

if(failures)
    string(REPLACE ";" "\n  " msg "${failures}")
    message(FATAL_ERROR "${TAG}: FAILED\n  ${msg}")
endif()
message("${TAG}: OK (${n_cases} cases, mode ${MODE})")
