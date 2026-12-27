# MG-769 amendment 001 (FZ-01 F1-F5, FZ-02 safeguard 5) evidence.r6_fz01_freeze_tools: the registered-mode rule that a
# run of record takes only the frozen <bin-root>/release/mg_evidence and its poller, on planted inputs only.
#   F1  config_record hashes mg_evidence and mg_evidence_poll in a synthetic frozen release folder (copies of the dev
#       binaries); a missing tool is a problem; make_program_problem refuses a Vivado or other PATH ninja.
#   F2  run_experiment.py / evidence.py (the E26 nested run-all form) refuse before anything runs: no frozen tool while a
#       dev tree exists, MG_EVIDENCE or --evidence-bin naming other bytes, --dev-bin; dry runs keep the fallback.
#   F3  `mg_evidence preflight` (registered): pass from the frozen copy with its poller; refused for a --bin-root other
#       than the record's bin_root, a tool started outside <bin-root>/release, a missing poller.
#   F4  `mg_evidence run step evidence`: registered state without a release folder is a StepError; dry falls back.
#   F5  `mg_evidence run` (dry, planted) records run_environment (Python path and version, autocrlf, MG_* names) and
#       never a planted *KEY* or *TOKEN* variable.
#   S2  safeguard 2: with PYTHONDONTWRITEBYTECODE unset by the caller, the F5 dry run (it imports the planted analysis)
#       records PYTHONDONTWRITEBYTECODE=1 and leaves no __pycache__ under scripts/; a planted ignored __pycache__ under
#       scripts/ makes the registered preflight and a registered run refuse dirty_tree.
#   (a) `evidence.py build-freeze --check-only` on the dev checkout answers its verdict and builds nothing.
# Writes only below WORK. Never a real freeze, never out/, never a registered input.
#   cmake -DEXE=<mg_evidence> -DSTANDIN=<stand-in CLI> -DSRC=<tests/evidence/runner> -DREPO=<repo> -DPYTHON=<py>
#         -DGIT=<git> -DWORK=<dir> -P tests/evidence/freeze_tools/freeze_tools.cmake
cmake_minimum_required(VERSION 3.25)
foreach(v EXE STANDIN SRC REPO PYTHON GIT WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "fz01: -D${v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
get_filename_component(EXT "${EXE}" EXT)
get_filename_component(TOOLDIR "${EXE}" DIRECTORY)
set(POLL "${TOOLDIR}/mg_evidence_poll${EXT}")
# run-all's self-check observer, frozen with the tools. CMake passes its real path: in the Qt-free core build
# (macOS core job) mg_repo_check is not in the folder of mg_evidence. Next to mg_evidence when not passed.
if(NOT OBSERVER)
    set(OBSERVER "${TOOLDIR}/mg_repo_check${EXT}")
endif()
set(RUNNER "${REPO}/scripts/experiments/run_experiment.py")
set(EVPY "${REPO}/scripts/experiments/evidence.py")
set(REC_REL "docs/lab/engineering/rounds/round6/evidence-build.json")
set(failures "")
set(n 0)
macro(check cond what)  # cond is re-parsed, so quoted operands keep their quotes
    math(EXPR n "${n} + 1")
    cmake_language(EVAL CODE "if(${cond})\nset(_ok TRUE)\nelse()\nset(_ok FALSE)\nendif()")
    if(NOT _ok)
        list(APPEND failures "${what}")
        message(STATUS "FAIL: ${what}")
    endif()
endmacro()
set(NOENV ${CMAKE_COMMAND} -E env --unset=MG_EVIDENCE)

# planted repository (the MG-915 runner plant) committed; a frozen folder <bin>/release with the stand-in CLI, its
# version.json and copies of mg_evidence, mg_evidence_poll and mg_repo_check; the record names <bin> as bin_root.
function(plant root bin)
    file(REMOVE_RECURSE "${root}" "${bin}")
    file(COPY "${SRC}/plant/repo/" DESTINATION "${root}")
    # MG-2084: the guard of run and run-all fails closed without the dated sealed list
    file(MAKE_DIRECTORY "${root}/docs/lab/engineering/rounds/round6/results")
    file(COPY_FILE "${REPO}/docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json" "${root}/docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json")
    foreach(e e01 e02 e03)
        file(CONFIGURE OUTPUT "${root}/scripts/experiments/${e}/analysis.py" CONTENT "\"\"\"Planted analysis (FZ-01 tests).\"\"\"\n\n\ndef analyze(ctx):\n    return {\"outcome\": \"not_run\", \"reason\": \"planted analysis\"}\n" @ONLY NEWLINE_STYLE UNIX)
    endforeach()
    file(MAKE_DIRECTORY "${bin}/release")
    file(COPY_FILE "${STANDIN}" "${bin}/release/midigenesis_studio_core${EXT}")
    file(COPY_FILE "${SRC}/plant/version.json" "${bin}/release/version.json")
    file(COPY_FILE "${EXE}" "${bin}/release/mg_evidence${EXT}")
    file(COPY_FILE "${POLL}" "${bin}/release/mg_evidence_poll${EXT}")
    file(COPY_FILE "${OBSERVER}" "${bin}/release/mg_repo_check${EXT}")
    file(READ "${root}/${REC_REL}" t)
    string(JSON t SET "${t}" bin_root "\"${bin}\"")
    file(WRITE "${root}/${REC_REL}" "${t}\n")
    set(env ${CMAKE_COMMAND} -E env GIT_AUTHOR_NAME=planted GIT_AUTHOR_EMAIL=planted@example.invalid
        GIT_COMMITTER_NAME=planted GIT_COMMITTER_EMAIL=planted@example.invalid GIT_AUTHOR_DATE=2026-12-01T00:00:00Z
        GIT_COMMITTER_DATE=2026-12-01T00:00:00Z)
    execute_process(COMMAND "${GIT}" init -q "${root}" OUTPUT_QUIET ERROR_QUIET)
    execute_process(COMMAND "${GIT}" -C "${root}" config core.autocrlf false OUTPUT_QUIET ERROR_QUIET)
    execute_process(COMMAND "${GIT}" -C "${root}" add -A OUTPUT_QUIET ERROR_QUIET)
    execute_process(COMMAND ${env} "${GIT}" -C "${root}" commit -q -m planted RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "fz01: planted commit failed in ${root}")
    endif()
endfunction()

# ---- F1 and safeguard 5: the freeze's record of the tools, the make-program refusal ----
set(F1 "${WORK}/f1")
file(MAKE_DIRECTORY "${F1}/release")
file(COPY_FILE "${EXE}" "${F1}/release/mg_evidence${EXT}")
file(COPY_FILE "${POLL}" "${F1}/release/mg_evidence_poll${EXT}")
file(COPY_FILE "${OBSERVER}" "${F1}/release/mg_repo_check${EXT}")
file(COPY_FILE "${EXE}" "${F1}/release/mg_real_run${EXT}")  # a stand-in: config_record checks presence and sha256 only
file(SHA256 "${EXE}" want_tool)
file(SHA256 "${POLL}" want_poll)
file(WRITE "${WORK}/f1.py" [=[
import json, sys
from pathlib import Path
sys.path.insert(0, sys.argv[1])
import evidence as E
base = Path(sys.argv[2])
entry, problems = E.config_record("release", base, "0" * 40)
out = {"sums": entry["binary_sha256"], "tools": entry["tools"], "problems": problems,
       "command": entry["build_command"], "other": E.FREEZE_TOOLS.get("core-release")}
(base / "release" / ("mg_evidence_poll" + Path(sys.argv[3]).suffix)).unlink()
out["missing"] = E.config_record("release", base, "0" * 40)[1]
out["vivado"] = E.make_program_problem("C:/AMDDesignTools/2025.1/Vivado/bin/ninja.exe")
out["path_ninja"] = E.make_program_problem("C:/tools/ninja/ninja.exe")
out["vs_ninja"] = E.make_program_problem("C:/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/"
                                         "CommonExtensions/Microsoft/CMake/Ninja/ninja.exe")
out["msbuild"] = E.make_program_problem("C:/Program Files/Microsoft Visual Studio/18/Community/MSBuild/Current/Bin/"
                                        "amd64/MSBuild.exe")
# A Visual Studio generator tree caches no CMAKE_MAKE_PROGRAM (CMake 4.x): the instance's MSBuild.exe stands in.
inst = base / "vs" / "Microsoft Visual Studio" / "18" / "Community"
def tree(name, lines):
    t = base / "vs" / name
    t.mkdir(parents=True, exist_ok=True)
    (t / "CMakeCache.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    return t
vs = tree("vs_tree", ["CMAKE_GENERATOR:INTERNAL=Visual Studio 18 2026", f"CMAKE_GENERATOR_INSTANCE:INTERNAL={inst.as_posix()}"])
out["vs_missing"] = E.tree_make_program(vs)
msb = inst / "MSBuild" / "Current" / "Bin" / "amd64" / "MSBuild.exe"
msb.parent.mkdir(parents=True, exist_ok=True)
msb.write_bytes(b"planted")
out["vs_found"] = E.tree_make_program(vs)
out["vs_found_problem"] = E.make_program_problem(out["vs_found"])
nj = tree("ninja_tree", ["CMAKE_GENERATOR:INTERNAL=Ninja Multi-Config", "CMAKE_MAKE_PROGRAM:FILEPATH=C:/tools/ninja/ninja.exe"])
out["ninja_kept"] = E.tree_make_program(nj)
print(json.dumps(out))
]=])
execute_process(COMMAND "${PYTHON}" -I "${WORK}/f1.py" "${REPO}/scripts/experiments" "${F1}" "${EXE}"
                RESULT_VARIABLE rc OUTPUT_VARIABLE so ERROR_VARIABLE se)
check("rc EQUAL 0" "F1 config_record ran (${rc}: ${se})")
if(rc EQUAL 0)
    string(JSON s1 ERROR_VARIABLE e1 GET "${so}" sums mg_evidence)
    string(JSON s2 ERROR_VARIABLE e2 GET "${so}" sums mg_evidence_poll)
    check("\"${s1}\" STREQUAL \"${want_tool}\" AND \"${s2}\" STREQUAL \"${want_poll}\"" "F1 tools hashed in binary_sha256: ${so}")
    string(JSON tl GET "${so}" tools)
    check("tl MATCHES \"mg_evidence_poll\" AND tl MATCHES \"mg_repo_check\" AND tl MATCHES \"mg_real_run\"" "F1 tools listed (the paid-run client included): ${tl}")
    string(JSON cmd GET "${so}" command)
    check("cmd MATCHES \"--target .*mg_evidence mg_evidence_poll mg_repo_check mg_real_run\"" "F1 build command names the tools: ${cmd}")
    string(JSON pr GET "${so}" problems)
    check("NOT pr MATCHES \"mg_evidence\"" "F1 no tool problem when both are there: ${pr}")
    string(JSON miss GET "${so}" missing)
    check("miss MATCHES \"release: mg_evidence_poll missing\"" "F1 a missing poller is a problem: ${miss}")
    string(JSON other GET "${so}" other)
    check("other STREQUAL \"null\" OR other STREQUAL \"\"" "F1 tools only in release: ${other}")
    foreach(k vivado path_ninja)
        string(JSON v GET "${so}" ${k})
        check("v MATCHES \"is not the Visual Studio/MSVC ninja\"" "safeguard 5 ${k} refused: ${v}")
    endforeach()
    foreach(k vs_ninja msbuild)
        string(JSON v GET "${so}" ${k})
        check("v STREQUAL \"null\" OR v STREQUAL \"\"" "safeguard 5 ${k} accepted: ${v}")
    endforeach()
    string(JSON v GET "${so}" vs_missing)
    check("v STREQUAL \"\"" "safeguard 5 VS tree without the instance's MSBuild.exe: none (refused as not recorded): ${v}")
    string(JSON v GET "${so}" vs_found)
    check("v MATCHES \"/MSBuild/Current/Bin/amd64/MSBuild.exe$\"" "safeguard 5 VS tree takes the instance's MSBuild.exe: ${v}")
    string(JSON v GET "${so}" vs_found_problem)
    check("v STREQUAL \"null\" OR v STREQUAL \"\"" "safeguard 5 the instance's MSBuild.exe accepted: ${v}")
    string(JSON v GET "${so}" ninja_kept)
    check("v STREQUAL \"C:/tools/ninja/ninja.exe\"" "safeguard 5 a cached make program is kept as is: ${v}")
endif()

# ---- (a) build-freeze --check-only on the dev checkout: a verdict, no build (--commit HEAD: a CI checkout of
# another branch has no local main) ----
execute_process(COMMAND "${PYTHON}" -I "${EVPY}" build-freeze --check-only --commit HEAD --root "${REPO}" RESULT_VARIABLE rc
                OUTPUT_VARIABLE so ERROR_VARIABLE se TIMEOUT 600)
check("so MATCHES \"midigenesis.r6.evidence_build_freeze.v1\" AND so MATCHES \"outcome\"" "check-only verdict (${rc}): ${so} ${se}")

# ---- F2: registered refusals of the thin runners, before anything runs ----
set(R "${WORK}/f2/root")
set(B "${WORK}/f2/bin")
plant("${R}" "${B}")
set(OTHER "${WORK}/f2/other${EXT}")
file(COPY_FILE "${POLL}" "${OTHER}")  # bytes that are not the frozen mg_evidence
set(EMPTY "${WORK}/f2/empty")
file(MAKE_DIRECTORY "${EMPTY}/release")
file(COPY_FILE "${STANDIN}" "${EMPTY}/release/midigenesis_studio_core${EXT}")
function(runner_case label want_rc want_text)  # ARGN: the command
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE so ERROR_VARIABLE se TIMEOUT 600)
    set(ok TRUE)
    if(NOT want_rc STREQUAL "any" AND NOT rc EQUAL want_rc)
        set(ok FALSE)
    endif()
    if(want_text MATCHES "^!")
        string(SUBSTRING "${want_text}" 1 -1 t)
        string(FIND "${so}${se}" "${t}" at)
        if(NOT at EQUAL -1)
            set(ok FALSE)
        endif()
    elseif(NOT want_text STREQUAL "")
        string(FIND "${so}${se}" "${want_text}" at)
        if(at EQUAL -1)
            set(ok FALSE)
        endif()
    endif()
    if(NOT ok)
        set(failures "${failures};F2 ${label}: exit ${rc}: ${so} ${se}" PARENT_SCOPE)
        message(STATUS "FAIL: F2 ${label}")
    endif()
endfunction()
math(EXPR n "${n} + 9")
# a dev tree only (the slot build next to the repository; no frozen tool): refused, never the dev tree
runner_case("dev tree only" 7 "mg_evidence${EXT} missing (a registered run takes only the frozen"
            ${NOENV} "${PYTHON}" -I "${RUNNER}" E03 --bin-root "${EMPTY}" --root "${R}")
runner_case("MG_EVIDENCE other bytes" 7 "MG_EVIDENCE"
            ${CMAKE_COMMAND} -E env "MG_EVIDENCE=${OTHER}" "${PYTHON}" -I "${RUNNER}" E03 --bin-root "${B}" --root "${R}")
runner_case("--evidence-bin other bytes" 7 "--evidence-bin"
            ${NOENV} "${PYTHON}" -I "${RUNNER}" E03 --bin-root "${B}" --evidence-bin "${OTHER}" --root "${R}")
runner_case("--dev-bin" 7 "--dev-bin in a registered run"
            ${NOENV} "${PYTHON}" -I "${RUNNER}" E03 --bin-root "${B}" --dev-bin "${B}/release" --root "${R}")
runner_case("MG_EVIDENCE same bytes runs the frozen copy" any "!refused: wrong_build: MG_EVIDENCE"
            ${CMAKE_COMMAND} -E env "MG_EVIDENCE=${EXE}" "${PYTHON}" -I "${RUNNER}" E03 --bin-root "${B}" --root "${R}"
            --out "${WORK}/f2/out-same")
# E26's nested form: evidence.py run-all --bin-root inherits the rule
runner_case("E26 run-all, no frozen tool" 7 "a registered run takes only the frozen"
            ${NOENV} "${PYTHON}" -I "${EVPY}" run-all --root "${R}" --out "${WORK}/f2/runall" --bin-root "${EMPTY}")
runner_case("E26 run-all, MG_EVIDENCE other bytes" 7 "MG_EVIDENCE"
            ${CMAKE_COMMAND} -E env "MG_EVIDENCE=${OTHER}" "${PYTHON}" -I "${EVPY}" run-all --root "${R}"
            --out "${WORK}/f2/runall2" --bin-root "${B}")
# dry and mock runs keep the old lookup (MG_EVIDENCE first)
runner_case("dry run keeps MG_EVIDENCE" any "!refused: wrong_build"
            ${CMAKE_COMMAND} -E env "MG_EVIDENCE=${EXE}" "${PYTHON}" -I "${RUNNER}" E03 --bin-root "${EMPTY}" --dry-run
            --root "${R}")
runner_case("mock run keeps MG_EVIDENCE" any "!refused: wrong_build"
            ${CMAKE_COMMAND} -E env "MG_EVIDENCE=${EXE}" "${PYTHON}" -I "${RUNNER}" E03 --bin-root "${EMPTY}" --mock
            --root "${R}")

# ---- F3: the registered preflight takes only the frozen folder ----
set(R3 "${WORK}/f3/root")
set(B3 "${WORK}/f3/bin")
plant("${R3}" "${B3}")
function(preflight label tool want_rc want_text)  # ARGN: extra arguments
    execute_process(COMMAND "${tool}" preflight --root "${R3}" --entry E03 ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE so
                    ERROR_VARIABLE se TIMEOUT 600)
    string(FIND "${so}${se}" "${want_text}" at)
    if(NOT rc EQUAL want_rc OR at EQUAL -1)
        set(failures "${failures};F3 ${label}: exit ${rc}: ${so} ${se}" PARENT_SCOPE)
        message(STATUS "FAIL: F3 ${label}")
    endif()
endfunction()
math(EXPR n "${n} + 4")
preflight("frozen copy with its poller passes" "${B3}/release/mg_evidence${EXT}" 0 "\"outcome\": \"pass\"" --bin-root "${B3}")
preflight("tool outside the frozen folder" "${EXE}" 7 "is not the frozen" --bin-root "${B3}")
file(COPY "${B3}/" DESTINATION "${WORK}/f3/copy")
preflight("bin-root other than the record's" "${WORK}/f3/copy/release/mg_evidence${EXT}" 7
          "is not the evidence-build record's bin_root" --bin-root "${WORK}/f3/copy")
file(REMOVE "${B3}/release/mg_evidence_poll${EXT}")
preflight("poller missing" "${B3}/release/mg_evidence${EXT}" 7 "mg_evidence_poll missing in" --bin-root "${B3}")

# ---- safeguard 2: an ignored leftover under an input class (a planted __pycache__) is refused, never ignored ----
set(R2 "${WORK}/s2/root")
set(B2 "${WORK}/s2/bin")
plant("${R2}" "${B2}")
file(WRITE "${R2}/.gitignore" "__pycache__/\n")
execute_process(COMMAND "${GIT}" -C "${R2}" add .gitignore OUTPUT_QUIET ERROR_QUIET)
execute_process(COMMAND ${CMAKE_COMMAND} -E env GIT_AUTHOR_NAME=planted GIT_AUTHOR_EMAIL=planted@example.invalid
                        GIT_COMMITTER_NAME=planted GIT_COMMITTER_EMAIL=planted@example.invalid
                        "${GIT}" -C "${R2}" commit -q -m ignore OUTPUT_QUIET ERROR_QUIET)
set(R3_SAVED "${R3}")
set(R3 "${R2}")
math(EXPR n "${n} + 2")
preflight("safeguard 2 clean planted tree passes" "${B2}/release/mg_evidence${EXT}" 0 "\"outcome\": \"pass\"" --bin-root "${B2}")
file(WRITE "${R2}/scripts/experiments/e03/__pycache__/analysis.cpython-312.pyc" "planted")
preflight("safeguard 2 planted __pycache__ under scripts/ refused" "${B2}/release/mg_evidence${EXT}" 7
          "ignored or untracked files under the input classes" --bin-root "${B2}")
execute_process(COMMAND ${NOENV} "${B2}/release/mg_evidence${EXT}" run --entry E03 --root "${R2}" --bin-root "${B2}"
                        --python "${PYTHON}" --runner "${RUNNER}" --clock 2026-12-08T00:00:00Z
                RESULT_VARIABLE rc OUTPUT_VARIABLE so ERROR_VARIABLE se TIMEOUT 600)
string(FIND "${so}${se}" "dirty_tree" at)
check("rc EQUAL 7 AND NOT at EQUAL -1" "safeguard 2 registered run with a planted __pycache__ refused dirty_tree: ${rc} ${so} ${se}")
set(R3 "${R3_SAVED}")

# ---- safeguard 2: a --root nested in another repository without its own .git is "not a git tree"; GIT_TRACE shows
# that no git status (or any command but rev-parse --show-toplevel) runs over the enclosing repository ----
set(PN "${WORK}/s2n/parent")
set(BN "${WORK}/s2n/bin")
plant("${PN}/root" "${BN}")
file(REMOVE_RECURSE "${PN}/root/.git")
file(WRITE "${PN}/parent.txt" "enclosing repository\n")
execute_process(COMMAND "${GIT}" init -q "${PN}" OUTPUT_QUIET ERROR_QUIET)
execute_process(COMMAND "${GIT}" -C "${PN}" add parent.txt OUTPUT_QUIET ERROR_QUIET)
execute_process(COMMAND ${CMAKE_COMMAND} -E env GIT_AUTHOR_NAME=planted GIT_AUTHOR_EMAIL=planted@example.invalid
                        GIT_COMMITTER_NAME=planted GIT_COMMITTER_EMAIL=planted@example.invalid
                        "${GIT}" -C "${PN}" commit -q -m parent OUTPUT_QUIET ERROR_QUIET)
foreach(form preflight run)
    set(trace "${WORK}/s2n/${form}.trace")
    file(REMOVE "${trace}")
    if(form STREQUAL "preflight")
        set(cmd preflight --root "${PN}/root" --entry E03 --bin-root "${BN}")
    else()
        set(cmd run --entry E03 --root "${PN}/root" --bin-root "${BN}" --python "${PYTHON}" --runner "${RUNNER}"
            --clock 2026-12-08T00:00:00Z)
    endif()
    execute_process(COMMAND ${CMAKE_COMMAND} -E env --unset=MG_EVIDENCE "GIT_TRACE=${trace}" "${BN}/release/mg_evidence${EXT}"
                            ${cmd} RESULT_VARIABLE rc OUTPUT_VARIABLE so ERROR_VARIABLE se TIMEOUT 600)
    string(FIND "${so}${se}" "not a git tree" at)
    check("rc EQUAL 7 AND NOT at EQUAL -1" "safeguard 2 nested root (${form}) refused as not a git tree: ${rc} ${so} ${se}")
    set(ran "")
    if(EXISTS "${trace}")
        file(STRINGS "${trace}" ran REGEX "trace: (built-in|exec|run_command): ")
        list(FILTER ran EXCLUDE REGEX "rev-parse --show-toplevel")
    endif()
    list(LENGTH ran nran)
    string(REPLACE ";" " | " shownran "${ran}")
    check("nran EQUAL 0" "safeguard 2 nested root (${form}): only rev-parse --show-toplevel runs, never a command over the enclosing repository: ${shownran}")
endforeach()
# the same rootless root in dry runs (research certificate B, E90's clean value): the driving tree reads "not a git
# tree" with no commit, and GIT_TRACE shows only rev-parse --show-toplevel, never HEAD or status of the enclosing one
foreach(form preflight run)
    set(trace "${WORK}/s2n/${form}-dry.trace")
    file(REMOVE "${trace}")
    if(form STREQUAL "preflight")
        set(cmd preflight --root "${PN}/root" --entry E03 --dry-run)
    else()
        set(cmd run --entry E03 --root "${PN}/root" --dry-run --python "${PYTHON}" --runner "${RUNNER}"
            --clock 2026-12-08T00:00:00Z)
    endif()
    execute_process(COMMAND ${CMAKE_COMMAND} -E env --unset=MG_EVIDENCE "GIT_TRACE=${trace}" "${BN}/release/mg_evidence${EXT}"
                            ${cmd} RESULT_VARIABLE rc OUTPUT_VARIABLE so ERROR_VARIABLE se TIMEOUT 600)
    if(form STREQUAL "preflight")
        string(FIND "${so}" "dry run (clean: False)" at)
        check("rc EQUAL 0 AND NOT at EQUAL -1" "safeguard 2 rootless dry preflight reads not clean: ${rc} ${so} ${se}")
    else()
        set(dm "")
        file(GLOB_RECURSE dms "${PN}/root/out/*/manifest.json")
        foreach(f IN LISTS dms)
            file(READ "${f}" dm)
        endforeach()
        string(JSON dc ERROR_VARIABLE e1 GET "${dm}" driving_commit)
        string(JSON dk ERROR_VARIABLE e2 GET "${dm}" driving_clean)
        check("NOT dm STREQUAL \"\" AND dc STREQUAL \"\" AND dk STREQUAL \"OFF\"" "safeguard 2 rootless dry run: driving_commit ${dc}, driving_clean ${dk} (${rc} ${se})")
    endif()
    set(ran "")
    if(EXISTS "${trace}")
        file(STRINGS "${trace}" ran REGEX "trace: (built-in|exec|run_command): ")
        list(FILTER ran EXCLUDE REGEX "rev-parse --show-toplevel")
    endif()
    list(LENGTH ran nran)
    string(REPLACE ";" " | " shownran "${ran}")
    check("nran EQUAL 0" "safeguard 2 rootless dry ${form}: only rev-parse --show-toplevel runs: ${shownran}")
endforeach()

# ---- safeguard 5: a registered run refuses a TEMP that lies inside --root or inside any git repository ----
set(R4 "${WORK}/s5/root")
set(B4 "${WORK}/s5/bin")
plant("${R4}" "${B4}")
file(MAKE_DIRECTORY "${PN}/tmp-in-repo")  # inside the s2n parent repository (its own .git)
foreach(tcase "under-root|${R4}/out/tmp|inside --root" "in-repo|${PN}/tmp-in-repo|inside a git repository")
    string(REPLACE "|" ";" parts "${tcase}")
    list(GET parts 0 label)
    list(GET parts 1 tdir)
    list(GET parts 2 want)
    file(MAKE_DIRECTORY "${tdir}")
    execute_process(COMMAND ${CMAKE_COMMAND} -E env --unset=MG_EVIDENCE "TEMP=${tdir}" "TMP=${tdir}" "TMPDIR=${tdir}"
                            "${B4}/release/mg_evidence${EXT}" preflight --root "${R4}" --entry E03 --bin-root "${B4}"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE so ERROR_VARIABLE se TIMEOUT 600)
    string(FIND "${so}${se}" "${want}" at)
    check("rc EQUAL 7 AND NOT at EQUAL -1" "safeguard 5 TEMP ${label} refused: ${rc} ${so} ${se}")
endforeach()
file(REMOVE_RECURSE "${R4}/out")
execute_process(COMMAND ${NOENV} "${B4}/release/mg_evidence${EXT}" preflight --root "${R4}" --entry E03 --bin-root "${B4}"
                RESULT_VARIABLE rc OUTPUT_VARIABLE so ERROR_VARIABLE se TIMEOUT 600)
check("rc EQUAL 0" "safeguard 5 the same root passes with the test's own TEMP (outside every checkout): ${rc} ${so} ${se}")

# ---- research ruling (b): E26 arm B's clean-room bin-root, accepted only through the parent's record (argv) ----
file(WRITE "${WORK}/cleanroom_record.py" [=[
import hashlib, json, sys
from pathlib import Path
root, binr, out, commit = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]), sys.argv[4]
rec = json.loads((root / "docs/lab/engineering/rounds/round6/evidence-build.json").read_text(encoding="utf-8"))
doc = {"schema": "midigenesis.r6.cleanroom_build.v1", "parent_entry": "E26", "root": str(root.resolve()),
       "commit": commit or rec["source_commit"], "preset": "planted-release", "configure_preset": "planted",
       "bin_root": str(binr.resolve()), "evidence_build": rec,
       "binary_sha256": {p.name: hashlib.sha256(p.read_bytes()).hexdigest()
                         for p in sorted((binr / "release").iterdir()) if p.is_file()}}
out.parent.mkdir(parents=True, exist_ok=True)
out.write_text(json.dumps(doc, indent=2, sort_keys=True) + "\n", encoding="utf-8")
]=])
set(RB "${WORK}/b/root")
set(BB "${WORK}/b/bin")
plant("${RB}" "${BB}")
function(cleanroom_record root bin out commit)
    execute_process(COMMAND "${PYTHON}" -I "${WORK}/cleanroom_record.py" "${root}" "${bin}" "${out}" "${commit}"
                    RESULT_VARIABLE rc ERROR_VARIABLE se)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "fz01: planted clean-room record failed: ${se}")
    endif()
endfunction()
function(armb label tool root bin rec want_rc want_text)
    execute_process(COMMAND "${tool}" preflight --root "${root}" --entry E03 --bin-root "${bin}" --cleanroom-record "${rec}"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE so ERROR_VARIABLE se TIMEOUT 600)
    string(FIND "${so}${se}" "${want_text}" at)
    if(NOT rc EQUAL want_rc OR at EQUAL -1)
        set(failures "${failures};arm B ${label}: exit ${rc}: ${so} ${se}" PARENT_SCOPE)
        message(STATUS "FAIL: arm B ${label}")
    endif()
endfunction()
math(EXPR n "${n} + 5")
cleanroom_record("${RB}" "${BB}" "${WORK}/b/parent/cleanroom.json" "")
armb("recorded clean-room folder accepted" "${BB}/release/mg_evidence${EXT}" "${RB}" "${BB}" "${WORK}/b/parent/cleanroom.json"
     0 "\"outcome\": \"pass\"")
file(COPY "${BB}/" DESTINATION "${WORK}/b/posing")
armb("another folder posing as arm B" "${WORK}/b/posing/release/mg_evidence${EXT}" "${RB}" "${WORK}/b/posing"
     "${WORK}/b/parent/cleanroom.json" 7 "is not the clean-room folder the parent E26 run recorded")
file(COPY "${BB}/" DESTINATION "${WORK}/b/tampered")
cleanroom_record("${RB}" "${WORK}/b/tampered" "${WORK}/b/parent/tampered.json" "")
file(APPEND "${WORK}/b/tampered/release/midigenesis_studio_core${EXT}" "tampered")
armb("tampered binary" "${WORK}/b/tampered/release/mg_evidence${EXT}" "${RB}" "${WORK}/b/tampered"
     "${WORK}/b/parent/tampered.json" 7 "differs from the parent's recorded sha256")
cleanroom_record("${RB}" "${BB}" "${WORK}/b/parent/commit.json" "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb")
armb("clean-room commit not the record's" "${BB}/release/mg_evidence${EXT}" "${RB}" "${BB}" "${WORK}/b/parent/commit.json"
     7 "clean-room commit bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb != evidence-build source_commit")
set(RO "${WORK}/b/other-root")
plant("${RO}" "${WORK}/b/other-bin")
armb("arm-B path given to a non-E26 run" "${BB}/release/mg_evidence${EXT}" "${RO}" "${BB}" "${WORK}/b/parent/cleanroom.json"
     7 "--root is not the clean-room worktree the parent E26 run recorded")
# the parent side (evidence.cleanroom_build): an existing folder and a worktree at another commit are refused before
# anything is configured or built
file(MAKE_DIRECTORY "${WORK}/b/parent-exists/bin")
file(WRITE "${WORK}/cleanroom_parent.py" [=[
import json, sys
from pathlib import Path
sys.path.insert(0, sys.argv[1])
import evidence as E
out = {}
for name, work in (("exists", sys.argv[3]), ("commit", sys.argv[4])):
    steps = []
    built = E.cleanroom_build(Path(sys.argv[2]), Path(sys.argv[2]), Path(work), steps)
    out[name] = {"built": built is not None, "steps": [s["name"] for s in steps]}
print(json.dumps(out, sort_keys=True))
]=])
execute_process(COMMAND "${PYTHON}" -I "${WORK}/cleanroom_parent.py" "${REPO}/scripts/experiments" "${RB}"
                        "${WORK}/b/parent-exists" "${WORK}/b/parent-commit" RESULT_VARIABLE rc OUTPUT_VARIABLE so
                        ERROR_VARIABLE se TIMEOUT 300)
string(JSON s_exists ERROR_VARIABLE j1 GET "${so}" exists steps 0)
string(JSON b_exists ERROR_VARIABLE j2 GET "${so}" exists built)
check("s_exists STREQUAL cleanroom_exists AND NOT b_exists" "arm B parent refuses an existing clean-room folder: ${so} ${se}")
string(JSON s_commit ERROR_VARIABLE j3 GET "${so}" commit steps 0)
string(JSON b_commit ERROR_VARIABLE j4 GET "${so}" commit built)
check("s_commit STREQUAL cleanroom_commit AND NOT b_commit" "arm B parent refuses a worktree at another commit: ${so} ${se}")

# ---- F4: the evidence step never takes another configuration in a registered run ----
function(step_case mode want_rc want_text)
    set(out "${WORK}/f4/${mode}")
    file(MAKE_DIRECTORY "${out}/.mg-run" "${WORK}/f4/bin/core-release")
    file(COPY_FILE "${EXE}" "${WORK}/f4/bin/core-release/mg_evidence${EXT}")
    set(bins "[[\"core-release\", \"${WORK}/f4/bin/core-release\"]]")
    file(WRITE "${out}/.mg-run/state.json" "{\"schema\": \"mg.evidence.run_state/1\", \"root\": \"${R3}\", \"out\": \"${out}\", \"songs_dir\": \"${out}/songs\", \"entry\": \"E03\", \"number\": \"03\", \"mode\": \"${mode}\", \"run_id\": \"planted\", \"mock\": false, \"seeds\": [], \"bin_dirs\": ${bins}, \"fixture_manifest\": null, \"fallback_active\": false, \"methods_refused\": [], \"tool\": \"\", \"poller\": \"\", \"seq\": 0, \"calls\": 0, \"exclusions\": 0, \"song_count\": 0}\n")
    file(WRITE "${out}/call.json" "{\"args\": [\"--help\"]}\n")
    execute_process(COMMAND "${EXE}" run step evidence --run "${out}" --call "${out}/call.json" RESULT_VARIABLE rc
                    OUTPUT_VARIABLE so ERROR_VARIABLE se TIMEOUT 300)
    set(ok TRUE)
    string(FIND "${so}${se}" "no release configuration folder for mg_evidence" at)
    if(want_text STREQUAL "refused" AND (NOT rc EQUAL want_rc OR at EQUAL -1))
        set(ok FALSE)
    elseif(want_text STREQUAL "fallback" AND NOT at EQUAL -1)
        set(ok FALSE)
    endif()
    if(NOT ok)
        set(failures "${failures};F4 ${mode}: exit ${rc}: ${so} ${se}" PARENT_SCOPE)
        message(STATUS "FAIL: F4 ${mode}")
    endif()
endfunction()
math(EXPR n "${n} + 2")
step_case(registered 5 refused)
step_case(dry any fallback)

# ---- F5 and safeguards 2/5: the run_environment record of a dry planted run ----
set(R5 "${WORK}/f5/root")
plant("${R5}" "${WORK}/f5/bin")
# PYTHONDONTWRITEBYTECODE is unset here (CTest sets it for every test): mg_evidence must set it itself
execute_process(COMMAND ${CMAKE_COMMAND} -E env --unset=PYTHONDONTWRITEBYTECODE
                        MG_FZ_PLANTED_API_KEY=plantedsecret1 MG_FZ_PLANTED_TOKEN=plantedsecret2
                        MIDIGENESIS_FZ_PLANTED_PLAIN=plantedvisible
                        "${EXE}" run --entry E03 --root "${R5}" --dev-bin "${WORK}/f5/bin/release" --python "${PYTHON}"
                        --runner "${RUNNER}" --clock 2026-12-08T00:00:00Z
                RESULT_VARIABLE rc OUTPUT_VARIABLE so ERROR_VARIABLE se TIMEOUT 600)
set(man "${R5}/out/r6-dry/E-03/manifest.json")
check("EXISTS \"${man}\"" "F5 dry run wrote a manifest (${rc}): ${so} ${se}")
if(EXISTS "${man}")
    file(READ "${man}" m)
    string(JSON py ERROR_VARIABLE e GET "${m}" run_environment python_interpreter)
    string(JSON pv ERROR_VARIABLE e2 GET "${m}" run_environment python_version)
    check("NOT py STREQUAL \"\" AND pv MATCHES \"^3[.]\"" "F5 python interpreter and version recorded: ${py} ${pv} ${e} ${e2}")
    string(JSON ac ERROR_VARIABLE e3 GET "${m}" run_environment git_core_autocrlf)
    check("ac STREQUAL \"false\"" "safeguard 2 core.autocrlf recorded: ${ac} ${e3}")
    string(JSON pl ERROR_VARIABLE e4 GET "${m}" run_environment variables MIDIGENESIS_FZ_PLANTED_PLAIN)
    check("pl STREQUAL \"plantedvisible\"" "safeguard 5 MIDIGENESIS_* recorded: ${pl} ${e4}")
    string(FIND "${m}" "plantedsecret" s1)
    string(FIND "${m}" "MG_FZ_PLANTED_API_KEY" s2)
    string(FIND "${m}" "MG_FZ_PLANTED_TOKEN" s3)
    check("s1 EQUAL -1 AND s2 EQUAL -1 AND s3 EQUAL -1" "safeguard 5 a planted *KEY*/*TOKEN* variable is not recorded")
    string(JSON wh ERROR_VARIABLE e5 GET "${m}" run_environment variables_withheld)
    check("wh GREATER_EQUAL 2" "safeguard 5 withheld count: ${wh} ${e5}")
    string(JSON bc ERROR_VARIABLE e6 GET "${m}" run_environment env_PYTHONDONTWRITEBYTECODE)
    check("bc EQUAL 1" "safeguard 2 PYTHONDONTWRITEBYTECODE=1 recorded: ${bc} ${e6}")
endif()
# safeguard 2: the dry run imported the planted analysis (scripts/experiments/e03/analysis.py) and left no cache
file(GLOB_RECURSE caches LIST_DIRECTORIES true "${R5}/scripts/*")
list(FILTER caches INCLUDE REGEX "(__pycache__|[.]pyc$)")
list(LENGTH caches ncache)
string(REPLACE ";" " " shown "${caches}")
check("ncache EQUAL 0" "safeguard 2 no __pycache__ under scripts/ after a dry run: ${shown}")
set(ran 0)
if(EXISTS "${R5}/out/r6-dry/E-03/result.json")
    set(ran 1)
endif()
check("ran EQUAL 1" "safeguard 2 the planted analysis ran (out/r6-dry/E-03/result.json)")

list(FILTER failures EXCLUDE REGEX "^$")
list(LENGTH failures nf)
if(nf GREATER 0)
    string(REPLACE ";" "\n  " shown "${failures}")
    message(FATAL_ERROR "fz01_freeze_tools: FAILED (${nf} of ${n})\n  ${shown}")
endif()
message(STATUS "fz01_freeze_tools: OK (${n} checks)")
