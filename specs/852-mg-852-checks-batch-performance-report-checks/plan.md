# Implementation Plan: Checks batch: performance report checks

**Branch**: `feat/mg-852-checks-performance` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/852-mg-852-checks-batch-performance-report-checks/spec.md`

## Summary

Port the seven Round 3 performance report scripts (`scripts/perf_baseline_check.py`, `frame_budget_check.py`,
`interaction_latency_check.py`, `workspace_scale_check.py`, `memory_budget_check.py`, `startup_resume_check.py`,
`performance_gate.py` with its `run` and `check` modes) to `mg_repo_check` subcommands (`perf-baseline`,
`frame-budget`, `interaction-latency`, `workspace-scale`, `memory-budget`, `startup-resume`, `performance-gate`),
switch their sixteen checker/record CTest registrations to the subcommands under the same names, pass expressions and
timeouts, point the six smoke drivers, the MG-551 runner and the owner GPU scripts at the subcommands, prove parity old
vs new on every recorded report, every fixture (smoke and record mode) and on gate runs of the three recorded run
folders, then delete the seven scripts in the switch commit. There are no Python harnesses under `tests/scripts/` for
these scripts (inventory: no "via harness" entry); their negatives are the fixture files of `tests/fixtures/perf`, which
stay and run in the C++ `--selftest` modes.

## Technical Context

**Language/Version**: C++20 (MSVC today; portable standard library only), CMake >= 3.25, CTest

**Primary Dependencies**: the MG-836 `mg_repo_check` framework (registry, `mg_add_repo_check`, CTest driver); the
MG-845 header `tools/repo_check/helpers/py_json.h` (Python-faithful JSON values with int/float/bool distinction,
`py::eq`, `py::str`/`repr`, `py::dumps`, `py::floatRepr`, `py::fixed`, `py::round`, `py::strip`); no new library

**Storage**: files only (JSON reports, gate manifest, gate summaries)

**Testing**: CTest; fixture self-tests (`--selftest DIR`, the old option and summary lines); planted over-budget cases
in each subcommand's framework self-test (`governance.r6_repo_check_helpers`)

**Target Platform**: Windows x64 now; code must stay portable (no Windows-only API)

**Project Type**: repository tooling (one CLI program)

**Performance Goals**: each check under 5 s (reports are at most a few hundred KiB)

**Constraints**: Qt-free, offline, no process start from C++, no `cmd`/`powershell` in new code or CMake, same `ERROR`
lines and pass lines, byte-identical `gate.json`/`gate.md`

**Scale/Scope**: 1,347 lines of Python; 16 `mg_add_repo_check` registrations; 6 smoke drivers

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC + CMake presets; code is portable standard C++20 |
| II Offline, deterministic core | Pass: no network, no provider; mg_core untouched (no src/ change) |
| III Modular, safe integrations | Pass: tooling only |
| V Test-first, evidence-backed | Pass: planted over-budget cases fail on a broken rule (red run recorded); parity before deletion |
| VI Honest quality | Pass: parity measured on real runs of both tools; no timing claims from CTest |
| VII Provenance, privacy | Pass: no credentials; evidence runs under the slot's `out/` folder; no home paths in evidence |

Re-checked after design: no violation.

## Project Structure

### Documentation (this feature)

```text
specs/852-mg-852-checks-batch-performance-report-checks/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/
├── perf_report.h (header-only)   # shared helpers of this batch: Python type tests (_num, isinstance int incl. bool),
│                                   # the PERSONAL pattern as a scanner, the string walk (_strings), report loading
│                                   # with Python exception names, the common report CLI and fixture self-test runner
├── perf_baseline.cpp              # subcommand perf-baseline
├── frame_budget.cpp               # subcommand frame-budget
├── interaction_latency.cpp        # subcommand interaction-latency (schemas v1 and v2)
├── workspace_scale.cpp            # subcommand workspace-scale
├── memory_budget.cpp              # subcommand memory-budget
├── startup_resume.cpp             # subcommand startup-resume
└── performance_gate.cpp           # subcommand performance-gate (run, check, --selftest)
tests/repo_check/
├── batches/r6-276.cmake           # the sixteen registrations of this batch
└── parity/r6-276.json             # parity record
tests/performance.cmake            # old Python registrations removed (pointer comments); smoke tests pass the
                                   # mg_repo_check path and subcommand instead of Python and the script
tests/perf/*_smoke.cmake (6)       # call `<mg_repo_check> <subcommand> --root <src> <report> --smoke`
scripts/run-performance-gate.ps1   # calls `mg_repo_check performance-gate run|check` from the build folder
cmake/owner/gpu_console_check.cmake # frame-budget record check through mg_repo_check (the PowerShell owner scripts
                                   # became cmake/owner/*.cmake in MG-865, merged from main)
```

## Design

1. **Subcommands** (contract: [contracts/cli.md](contracts/cli.md)). Each mirrors its script's options, rule order and
   messages exactly. Report subcommands: `REPORT [--record | --smoke]` (`perf-baseline`: `REPORT ... [--baseline |
   --smoke]`) and `--selftest FIXTURE_DIR`. Output `ERROR <basename>: <reason>` per violation and the old pass line;
   exit 0/1/2 as before. `performance-gate run RUN_DIR [--manifest M] [--contaminated R=REASON]...`, `check GATE_JSON
   [--manifest M]`, `--selftest DIR [--manifest M]`; the default manifest is
   `<root>/docs/lab/engineering/rounds/round3/performance/gate-manifest.json` (the script's path relative to itself).
2. **Python semantics** (perf_report.h, using py_json.h): JSON loaded with `py::loads` (int vs float kept, NaN and
   Infinity accepted as `json.loads` does, a BOM refused); `_num(v)` = int or float and not bool; plain
   `isinstance(v, int)` = int or bool (Python's bool subclass) and `isinstance(v, (int, float))` likewise; `==`/`!=`
   comparisons through `py::eq` (1 == 1.0, True == 1, order-free dicts); `is True`/`is not (x)` as a Bool type test;
   f-string values through `py::str`, `!r` through `py::repr`; `:.1f` through `py::fixed`; `round(x, 4)` through
   `py::round`; `f"{t:g}"` through `std::to_chars(general, 6)` (same as C `%g`); `round(x)` to int with banker's
   rounding; `math.ceil` for nearest rank; the slope with exact integer sums then one double division.
3. **PERSONAL pattern** `(?i)([a-z]:\\users\\|/home/|/users/[^/]+/|[\w.+-]+@[\w-]+\.[\w.]+)` as a scanner (std::regex
   has no Unicode `\w`): drive-letter users folder and `/home/` case-insensitively, `/users/<one or more non-slash>/`,
   and an e-mail shape (a word/`.+-` character before `@`, a run of word/`-` characters, `.`, a word or `.` character).
   Word characters: ASCII letters, digits, `_` and any non-ASCII code point (the convention of `pystyle.h`); the gate
   check scans `py::dumps(gate)` (ensure_ascii, so non-ASCII never reaches the scanner there).
4. **Uncaught Python exceptions** (for example a non-object row in a workspace-scale report, or a non-dict report given
   to the gate) end the script with a traceback on stderr and exit 1. The ports raise `py::Error` from the same
   accessors, print `Traceback (Python-compatible): <kind>` on stderr and exit 1, with no `ERROR` line on stdout.
5. **Fixture self-tests**: `--selftest DIR` runs the script's fixture table in the same order and prints the same
   failures and summary line (`... selftest OK cases=N`). The framework self-test (`--self-test`, and the shared
   `mg_repo_check self-test` of `governance.r6_repo_check_helpers`) runs the same table from
   `<root>/tests/fixtures/perf` plus planted over-budget cases built in memory from the valid fixture (FR-006).
6. **Gate run** writes `gate.json` with `py::dumps(gate, indent=2)` + newline and `gate.md` rendered as the script
   does; key order follows the script's dict construction (including `regressed` before `comparison` on the same-host
   branch); `run` is the last path component after stripping trailing separators.
7. **Registrations** (`tests/repo_check/batches/r6-276.cmake`): the sixteen names through `mg_add_repo_check` with the
   old pass expressions and the old 120 s timeout (set after the call, overriding the driver default of 300 s); the memory-budget and startup-resume pairs stay inside
   `if(MIDIGENESIS_BUILD_QT AND TARGET mg_gui)` as before so the `ctest -N` list of every preset is unchanged. The
   smoke tests stay in `tests/performance.cmake` (they need the Qt benchmarks) and pass
   `-DCHECK=$<TARGET_FILE:mg_repo_check> -DSUB=<subcommand> -DROOT=<source dir>` instead of `-DPY`/`-DCHECK=<script>`.
8. **Parity** (`.autonomy/evidence/MG-852/parity_run.py`, evidence only, `python -I`, run before deletion with the old
   scripts present): for each script, the recorded reports of its CTests in their CTest mode, every fixture of
   `tests/fixtures/perf` that the script's selftest uses, in both modes, both selftests, the unreadable-file case, and
   for the gate `check` on the three recorded gate summaries and the five gate fixtures, plus `run` on copies of the
   three recorded run folders (under `out/`) comparing exit code, stdout and the sha256 of `gate.json` and `gate.md`.
   Verdict = exit code, number of `ERROR` lines and the first 16 hex digits of the sha256 of the sorted `ERROR` lines.
   It writes `parity.md` and `tests/repo_check/parity/r6-276.json`. Paths are relative to the slot.
9. **Strength** (FR-003, SC-004): the planted over-budget cases (frame p95 above 16.7 ms labelled as meeting it,
   interaction p95 above 100 ms labelled as meeting it, retained workspace memory per version in record mode, a capped
   history above its cap, a gate value above the regression rule not flagged) are written first; a red run of the
   self-test against a subcommand whose rule body is still a stub shows them failing, recorded in
   `.autonomy/evidence/MG-852/red-planted.log`; after the port they are refused.

## Assumptions

- The 120 s timeouts are kept with `set_tests_properties` after each `mg_add_repo_check` call.
- The `ctest -N` name lists before and after are written sorted under `out/` and their diff is committed as
  `.autonomy/evidence/MG-852/ctest-names.diff` (empty when identical).
- `*_smoke` tests are registered with `add_test` and not via `mg_add_repo_check`, so they are not part of the
  batch-parity registrations; their checker step is covered by the same subcommand verdicts as `--smoke` parity cases.
- Python exception class names in `unreadable (...)` messages: `FileNotFoundError` for a missing file, `IsADirectoryError`
  or `PermissionError` as the OS reports, `JSONDecodeError` for a parse failure (incl. a BOM), `UnicodeDecodeError`
  for invalid UTF-8.
- Historical docs under docs/lab (research write-ups, inventories, plans) that name the old scripts stay as written.
- argparse usage errors (no report, both `--record` and `--smoke`) exit 2 with a one-line usage message on stderr; the
  exact argparse text is not reproduced.

## Known issues

- `\w` treats every non-ASCII code point as a word character, while Python uses Unicode alphanumerics; a report with a
  non-alphanumeric non-ASCII character adjacent to `@` could differ. No recorded report or fixture contains `@`.
- Integers beyond 64 bits in a report are read as floats (Python keeps them exact); no report has such values.
- Analyze A1 (LOW, applied): FR-009 had no explicit verification task; T018 now greps the new files for Windows-only
  headers, `cmd` and `powershell`.
- Analyze A2 (LOW): the smoke tests and the checker/record tests were guarded by `if(Python3_EXECUTABLE)`; the guard is
  dropped for the switched tests (Python is no longer needed), which changes the test list only on a host without
  Python, never on the presets' hosts.
- `docs/lab/owner/owner-validation.md` (research-owned) still names the deleted frame-budget script in one sentence; the
  change (`mg_repo_check frame-budget --record`) is handed to the research session in the final report.
