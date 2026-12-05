# Implementation Plan: Performance, timing and campaign runners as CMake scripts

**Branch**: `feat/mg-864-perf-timing-campaign-cmake` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/864-mg-864-performance-timing-and-campaign-runners-as-cmake/spec.md`

## Summary

Port the three PowerShell measurement runners (performance gate MG-551, build timing MG-639, campaign MG-129) to
`cmake -P` scripts under `cmake/`, keep their report fields except host sampling, switch the guides, record parity,
delete the PowerShell files in the switching commit, and add CTest `governance.r6_perf_runner_cmake`, which drives
every runner against a stand-in benchmark program, a tiny fixture CMake project and a small real campaign. The
batch parity record `tests/repo_check/parity/r6-288.json` makes `governance.r6_repo_check_batch_parity` verify that
the three replaced files are gone and that old and new verdicts agree.

## Technical Context

**Language/Version**: CMake script mode (`cmake -P`, CMake 3.29+ for `cmake_language(EXIT)`, falls back to
`message(FATAL_ERROR)` exit 1 on older CMake); one standard C++20 stand-in program for the test.

**Primary Dependencies**: `mg_repo_check performance-gate` (MG-852), `midigenesis campaign` CLI, the consolidated test
runners (`mg_studio_tests`, `mg_qt_tests`, `mg_core_tests`, each with `--list`), git (revision labels only).

**Storage**: files only (run folders, JSON reports, logs).

**Testing**: CTest `governance.r6_perf_runner_cmake` (new, add_test with a `cmake -P` driver),
`governance.r6_repo_check_batch_parity` (existing), `docs.check` (existing, stays green).

**Target Platform**: Windows x64 MSVC builds today; the scripts are portable (no OS-specific calls).

**Project Type**: build and measurement tooling (scripts, tests, docs).

**Performance Goals**: the CTest finishes within its 600 s timeout under gate load (fixture project and campaign are
small).

**Constraints**: Portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard C++20 plus CMake and
CTest only; no windows.h, COM, .NET, Win32 calls, `cmd` or `powershell` in the new code or its CMake. Qt-free, offline
(zero outbound connections, 0 USD), no download. No `src/` change (P2 boundary).

**Scale/Scope**: 3 runners, 1 helper file, 1 stand-in, 1 driver, 1 fixture project, 3 docs.

## Design

### Files

| File | Role |
|---|---|
| `cmake/perf_runner_common.cmake` | batch helpers (include only): exit with a code, JSON string quoting, epoch microseconds from `string(TIMESTAMP "%s.%f")`, seconds with one decimal, path normalisation, Qt bin folder from a build's `CMakeCache.txt` (`MG_QT_BIN_DIR`), host executable suffix, git revision label |
| `cmake/perf_gate.cmake` | performance gate runner (successor of the MG-551 PowerShell runner) |
| `cmake/build_timing.cmake` | build timing runner (successor of the MG-639 PowerShell runner) |
| `cmake/campaign.cmake` | campaign runner (successor of the MG-129 PowerShell runner) |
| `tests/repo_check/batches/r6-288.cmake` | registers `mg_perf_standin` and `governance.r6_perf_runner_cmake` (joins `MG_REPO_CHECK_REGISTRATIONS` under `performance-gate`) |
| `tests/repo_check/drivers/perf_standin.cpp` | stand-in benchmark / test runner (standard C++ only) |
| `tests/repo_check/drivers/r6-288-perf-runners.cmake` | test driver: every case below, prints `perf runners cmake: OK (<n> cases)` |
| `tests/repo_check/r6-288/timing-project/` | fixture project (CMakeLists.txt, CMakePresets.json with `windows-msvc` and `windows-msvc-core`, three touch files, one test) |
| `tests/repo_check/r6-288/expected-fields.json` | recorded field lists of the timing report, its steps and the campaign summary (old fields minus dropped ones) |
| `tests/repo_check/parity/r6-288.json` | batch parity record; `replaces` the three PowerShell files |
| `docs/guides/build.md`, `docs/guides/campaigns.md`, `docs/lab/engineering/rounds/round3/research/performance-gate.md` | name the new commands and the dropped sampling |
| `tests/performance.cmake` | comment points at `cmake/perf_gate.cmake` |
| `scripts/run-performance-gate.ps1`, `scripts/build_timing.ps1`, `scripts/run-campaign.ps1` | deleted in the switching commit |
| `.autonomy/evidence/MG-864/parity.md` (+ logs) | parity runs, ctest -N diff, test logs |

### perf_gate.cmake

Options (`-D`): `QUICK` (OFF), `OUT` (`.autonomy/evidence/MG-551`), `ONLY` (comma list), `BUILD`
(`build/windows-msvc/Release`), `MANIFEST` (repo manifest; passed as `--manifest` to `run`/`check` only when given),
`QT_BIN` (else env `MG_QT_BIN`, else `MG_QT_BIN_DIR` of `<BUILD>/../CMakeCache.txt`, else none), `STAMP` (UTC stamp
override, for reproducible test folders). Relative paths resolve against the repository root (the script's
`../`). Steps: read the manifest with `string(JSON)`; folder `run-<stamp>[-quick]`, refuse (exit 2) if it exists;
`revision.txt` = `git rev-parse --short HEAD` plus `+working-tree` when tracked files are dirty; for each report key
in manifest order: skipped by `ONLY` → `<key> skipped (ONLY)`; resolve the program (FR-003: `<BUILD>/<bench><suffix>`
first, else the first runner of `mg_studio_tests`, `mg_qt_tests`, `mg_core_tests` whose `--list` output names the
benchmark, run once per runner with a 60 s timeout); none → `<line> -> missing executable`; else run with
`execute_process(... TIMEOUT <timeout_s or 600> OUTPUT_FILE <key>.log ERROR_FILE <key>.log.err)` with
`QT_QPA_PLATFORM` set from the manifest (unset otherwise) and the Qt bin folder prepended to `PATH`; a timeout gives
`-> TIMEOUT after <n> s (killed after <secs> s); its metrics are not measured` and renames the report to `.partial`;
otherwise `-> exit <code> in <secs> s`; `commands.txt` rewritten after every benchmark. Then
`mg_repo_check performance-gate --root <repo> run <dir>` and `... check <dir>/gate.json`, append the result line, print
`gate folder: <dir> (run exit <a>, check exit <b>)`, exit 2 if check ≠ 0 else the run's exit.

### build_timing.cmake

Options: `PRESET` (required: `windows-msvc` | `windows-msvc-core`), `BINARY_DIR`, `LABEL`, `OUT_DIR` (required),
`STEPS` (`configure,clean-build,noop-build,touch-test,touch-core,touch-ast,ctest-list,ctest`), `JOBS` (8),
`SOURCE_ROOT` (repo), `CONFIG` (`Release` | `Debug`), `TARGET`, `CONFIGURE_ARGS` (CMake list), `TEST_TOUCH_FILE`,
`CORE_TOUCH_FILE`, `HEADER_TOUCH_FILE` (old defaults), `STEP_TIMEOUT` (14400 s). Refusals (exit 2, nothing run):
missing required option, unknown preset, configuration or step, the preset's own build tree (the four old names), a
configure step on a folder holding `CMakeCache.txt`, a missing touch file (checked before the step runs). Each step:
`execute_process(COMMAND <cmake|ctest> ... WORKING_DIRECTORY <source root> OUTPUT_FILE <log> ERROR_FILE <log>
TIMEOUT <STEP_TIMEOUT>)`, wall time from timestamps, touches with `file(TOUCH_NOCREATE)`; configure or clean-build
failure stops the loop. The ctest steps keep the old arguments (`-N`; `-j <jobs> --timeout 600 --output-on-failure
--no-tests=error`; core preset adds `-E ^(governance|docs)\.`). Report fields: see data-model.md;
`priority` = `inherited`, `logical_processors` from `cmake_host_system_information(NUMBER_OF_LOGICAL_CORES)`,
`vs_projects`/`autogen_projects` counted in the first `*.slnx` (null if none), `compiler_cache_status` from the cache,
`source_revision`/`source_dirty` from git (null when the source root is not a git checkout). Exit 1 if any step
failed.

### campaign.cmake

Options: `CONFIG`, `DIR` (required), `MAX_JOBS` (-1 = not passed), `RESUME` (OFF), `EXE` (else the four old build
candidates with the host suffix), `OUT_DIR` (`.`), `LABEL` (`campaign`), `TIMEOUT` (86400 s). Refusals (exit 2): no
`DIR`, no `CONFIG` without `RESUME`, no program. Runs `midigenesis campaign <config> --dir <dir> [--max-jobs N]` or
`campaign --resume <dir> [...]` with `OUTPUT_FILE <label>-stdout.log ERROR_FILE <label>-stderr.log TIMEOUT`, prints
the stdout log, writes `<label>-summary.json` (data-model.md), copying `status, stopReason, jobsCompleted, jobsTotal,
jobsRunThisSession, resumed, session, totals` from `<dir>/campaign_report.json` when present (`null` otherwise).
Exit: the campaign's exit code; at the timeout `exitCode` is null, a note says it was stopped, exit 1.

### Test driver cases (governance.r6_perf_runner_cmake)

Gate (stand-in copies as benchmark programs; stand-in reports are the manifest `baseline_file` reports copied under
their run file names): `gate.full` (exit 0, 6 `-> exit 0 in` lines, `{revision}` substituted, platform passed, the
check accepts `gate.json`); `gate.runner_resolution` (only runner stand-ins; each benchmark started as
`<runner> <bench> ...`; check accepts); `gate.quick_only` (`-quick` folder, quick args, `skipped (ONLY)` lines, and the runner's exit equals the run exit
recorded in `commands.txt` when the check passes, or 2 when it rejects);
`gate.timeout` (fixture manifest copy with `timeout_s` 2, stand-in sleeps after writing its report: `TIMEOUT after 2 s`,
`studio.json.partial`); `gate.missing_executable` (empty build: 6 `missing executable`, exit 2);
`gate.existing_folder` (same `STAMP` twice: second exit 2, no benchmark started); `gate.bad_manifest` (exit 2).
Timing (fixture project copied to the scratch folder): `timing.full` (exit 0, 8 steps all exit 0, logs present, field
lists equal the recorded ones); `timing.own_tree`, `timing.not_fresh`, `timing.unknown_step`, `timing.bad_preset`,
`timing.missing_touch` (exit 2, nothing built); `timing.configure_fails` (broken copy: exit 1, report with 1 step).
Campaign (real `midigenesis`, `tests/fixtures/campaign_small.json`): `campaign.start` (`MAX_JOBS` 1: exit 0, fields
equal, `jobsRunThisSession` 1); `campaign.resume` (exit 0, `resumed` true); `campaign.no_config`, `campaign.no_exe`
(exit 2); `campaign.timeout` (stand-in as program in sleep mode, `TIMEOUT` 2: exit 1, `exitCode` null).
Portability: `portable.no_shell` (the four new cmake files and the stand-in contain no `cmd`, `powershell`,
`windows.h` or `ComSpec`). Guides: `guides.commands` (each guide names its `cmake -P cmake/<runner>.cmake` command and its dropped-sampling
sentence) and `guides.no_deleted_scripts` (guides, `cmake/*.cmake`, `tests/performance.cmake` name none of the three
deleted files).

### Parity (FR-009)

Before deletion, on the base tree: old and new gate runner on the stand-in build (case `current-tree`) and on an empty
build (case `missing-executable`); old and new timing runner on the fixture project (case `timing-fixture`); old and
new campaign runner on the small campaign start and resume (case `campaign-fixture`). Verdict = exit code, defect
count, first 16 hex digits of the sha256 of the sorted defect lines (gate: the check's `ERROR` lines; timing and
campaign: one line per field-list difference against `expected-fields.json`). The real Release build case (old runner
reports every benchmark as a missing executable because the benchmarks now live in the consolidated runners; new
runner measures them) is recorded in parity.md as the defect this port fixes, with `ONLY=studio QUICK=ON`. ctest -N
list before and after recorded; the diff is `+governance.r6_perf_runner_cmake`.

## Assumptions

- The PowerShell runners have no CTest registration and no planted fixtures; parity cases are the runs above.
- "Report the R6-276 checks accept" applies to the gate run folder (`mg_repo_check performance-gate check`); for the
  timing report and the campaign summary acceptance is the recorded field list (no R6-276 checker exists).
- Usage errors and refusals exit 2 (repository convention: 2 unreadable/usage); the PowerShell scripts exited 1 on a
  thrown error. Recorded as an intended difference in parity.md.
- `governance.r6_perf_runner_cmake` is registered under the subcommand name `performance-gate` in the registrations
  list (it drives that subcommand), so batch parity checks its record.
- `docs/lab/engineering/rounds/round3/performance/gate.md` is a historical record of past runs and keeps the command
  that was used then.
- Research-owned files under docs/lab outside docs/lab/engineering naming the old scripts are not edited (listed in the
  report): docs/lab/process/cleanup-2026-12/scripts-inventory.md, docs/lab/round6/prompts.md,
  docs/lab/round6/ledger-proposal.json, docs/lab/round6/tools/blocks/a13_cpp_tooling.py.
- The product string in `src/evolution/campaign.cpp` that names the old campaign script is out of the P2 boundary
  (no src/ change); reported as a follow-up.

## Known issues

- The edge case "no Qt bin folder found" is not exercised by the test (it needs a build tree without a Qt cache
  entry); the runner logs `Qt bin folder: none` and continues (analyze F1, LOW).

- `src/evolution/campaign.cpp` campaign report note still names the deleted PowerShell campaign script (P2 boundary);
  follow-up product chore for the lead.

## Constitution Check

- I Native Windows toolchain: CMake + MSVC builds unchanged; no WSL/MinGW. PASS.
- II Offline core: no network, no download; `mg_core` untouched. PASS.
- V Test-first: driver cases written before the runners; parity before deletion. PASS.
- VI Honest measurement: dropped sampling stated in the guides; timeouts reported as not measured. PASS.
- VII Provenance/privacy: no home paths and no credentials in committed evidence or reports (runs under the slot's
  `out/`, logs redacted to `%USERPROFILE%`; the runners read no key or token). PASS.
- No attribution, MIT preserved. PASS.

## Project Structure

```text
specs/864-mg-864-performance-timing-and-campaign-runners-as-cmake/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/runners.md, tasks.md
cmake/{perf_runner_common,perf_gate,build_timing,campaign}.cmake
tests/repo_check/{batches/r6-288.cmake, drivers/perf_standin.cpp, drivers/r6-288-perf-runners.cmake,
                  r6-288/timing-project/, r6-288/expected-fields.json, parity/r6-288.json}
```
