# Implementation Plan: mg_ledger record, set, extend, wording and lint

**Branch**: `feat/mg-838-ledger-cpp-part2` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/838-mg-838-mg-ledger-record-set-extend-wording-and-lint/spec.md`

## Summary

Port the five ledger-writing and change-judging commands of `scripts/ledger.py` to the MG-837 program `mg_ledger`
(`tools/ledger/`): `record`, `set`, `extend` (rounds 4, 5, 6), `wording` and `lint` (with the frozen-spec part of
`scripts/premerge_check.py`). Extend the MG-837 differential harness so a case chooses its own arguments, write
commands are allowed, extra written files are compared, and both tools run with one fixed clock. Three CTest tests
(`governance.r6_ledger_cpp_record_diff`, `..._set_diff`, `..._lint_diff`) run every planted case of their folder on
scratch copies of the real ledger and compare exit codes, stdout and written bytes. `ledger.py` stays live (cutover
R6-264).

## Technical Context

**Language/Version**: C++20 (MSVC in the presets; standard library only) and CMake 3.28+ script mode.

**Primary Dependencies**: the MG-837 library `mg_ledger_lib` (ordered JSON, Python value rules, text, git through
`popen`, `validateLedger`). No Qt, no `mg_core`. Python 3 only as the reference side of the tests.

**Storage**: the ledger file (read and written atomically through a `.json.tmp` sibling, as `ledger.py save()`), gate
manifests, round extend manifests, the Round 6 id map, plan documents, `started.json` files (read).

**Testing**: CTest, three `cmake -P` harness runs (TIMEOUT 900 each).

**Target Platform**: Windows x64 now; no Windows-only API (portable rule).

**Project Type**: command-line development tool, never installed.

**Performance Goals**: each test within its 900 s timeout (about 15 to 20 cases; `set`, `extend` and `lint` call the
full validator or git per case).

**Constraints**: byte identity with `ledger.py`; portable rule (no `windows.h`, COM, .NET, Win32 calls, `cmd` or
`powershell` in new code or CMake); offline; no product source change; the live ledger is never written by tests.

**Scale/Scope**: about 1,500 lines of new C++, about 40 case files and about 100 lines of harness changes.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: built by the existing MSVC presets. |
| II Offline, Qt-free core | Pass: `mg_core` untouched; `mg_ledger` links no Qt and no network; it starts only local `git`. |
| III Modular, no downloads | Pass. |
| IV MIDI correctness | Not affected. |
| V Test-first, evidence | Pass: the three tests and their cases are written first and fail before the commands exist; evidence under `.autonomy/evidence/MG-838/`. |
| VI Honest quality | Pass: equivalence measured on real and planted data; deviations listed under Known issues. |
| VII Provenance, license | Pass: MIT; port of our own script. |

Re-check after Phase 1: unchanged (Pass).

## Design

### Commands (`tools/ledger/`)

| File | Content |
|---|---|
| `clock.h/.cpp` | `nowIso()`: `MG_LEDGER_NOW` when set (test clock, FR-007), else the UTC time as `YYYY-MM-DDTHH:MM:SS+00:00` (Python `now()`), computed with `std::chrono` only. |
| `output.h/.cpp` | `printArgs({...})`: Python `print(*args)` piecewise with the platform stdout encoding (moved from main.cpp); throws `PythonError` where Python raises `UnicodeEncodeError`. |
| `canon.h/.cpp` | `dumpCompact(v, sortKeys, ensureAscii)` for `canon()` (`sort_keys=True, separators=(",",":"), ensure_ascii=False`) and the id-map proposal notes (`ensure_ascii=False`, compact, key order kept). |
| `ledger.h/.cpp` | `saveLedger(paths, doc, crlf)`: sets top-level `updated_utc`, writes `<ledger>.tmp` (`with_suffix(".json.tmp")`) and renames over the ledger; `PlanFeature` gains name, phase, slug, scope, acceptance (full `parse_spec` regexes). |
| `validate.h/.cpp` | `idSetChange` and `docBlob` exposed as free functions for `wording` (same code the validator uses). |
| `commands.h/.cpp` | `cmdRecord`, `cmdSet`, `cmdWording`, `cmdLint` (with `frozen_findings` of premerge_check.py: `rev-parse --verify --quiet`, `diff --name-status --no-renames`, `cat-file --batch-check=%(objectname) %(objecttype)`), `cmdExtend` (ROUND4/5/6 configuration, `round_records`, `id_map_notes`, `build_manifest`, `plan_extend` with deep copy, canonical comparisons, the SHA-256 baseline digest, the validator and the prior-record check). Each follows its Python function line by line; names kept. |
| `main.cpp` | argument parsing for the five commands (`--opt value` and `--opt=value`, mutually exclusive groups, `int` parsing of `--round`/`--from`); usage errors exit 2. |

Error rule (MG-837): where Python raises (KeyError, ValueError, SystemExit with a message), `mg_ledger` prints the
reason on stderr, nothing more on stdout, exits 1 and does not save. `SystemExit("unknown feature X")` and
`SystemExit("invalid state X")` are on stderr in Python too, so stdout matches.

Line endings: `save` keeps the input's form (MG-837 A1); the write cases run with `NATIVE_EOL` so both tools see a
platform-newline input (CRLF on Windows, which `ledger.py` writes). `extend --write-manifest` writes LF in both (Python
`newline="\n"`).

### Harness changes (`tests/ledger_cpp/`, `cmake/MidiGenesisLedger.cmake`)

- `ledger_diff.cmake`: per case `CASE_ARGS` (overrides `COMMAND`; `@SIDE@` is replaced by the case's `py` or `cpp`
  folder so each tool writes its own output file), `COMPARE_FILES` (names under the side folders compared by
  SHA-256), `WRITES` set per case or globally, and `FIXED_NOW`: both tools get `MG_LEDGER_NOW`; `ledger.py` runs
  through `tests/ledger_cpp/fixed_now.py` (loads ledger.py as a module, replaces `now()` by the fixed value, calls
  `main()`), so ledger.py itself is unchanged. A case may also set `BEFORE_FILE`-style helper files in `CASE_DIR`.
- `mg_ledger_diff_command(... [WRITES] [FIXED_NOW <time>])` gains the two options.
- Case folders `cases/record/` (record and extend), `cases/set/` (set and wording), `cases/lint/`.

Tests (literal `add_test` names): `governance.r6_ledger_cpp_record_diff`, `governance.r6_ledger_cpp_set_diff`,
`governance.r6_ledger_cpp_lint_diff`; TIMEOUT 900, labels `governance;ledger_cpp`, registered `if(Python3_EXECUTABLE)`.
Reports go to `${CMAKE_BINARY_DIR}/ledger_cpp/<name>-report.md`; the evidence `ledger-diff.md` concatenates them.

### Files

tools/ledger/ (new clock, output, canon, commands files; ledger, validate, main, CMakeLists changed),
cmake/MidiGenesisLedger.cmake, tests/ledger_cpp/ (harness, `fixed_now.py`, three case folders, CMakeLists).
Boundary (P2): no src/ code.

### Data and fixtures

Copies of the real ledger; the recorded gate manifest of the newest passed feature (read from the ledger at test
time); the planted cases of tests/scripts/test_ledger.py (set refusals, no reopen and its override),
tests/scripts/test_ledger_wording.py (wording refusals), tests/r6/process/test_ledger_lint.py and
tests/r6/process/test_spec_frozen.py (lint findings), and the round extend manifests in
docs/lab/engineering/rounds/round{4,5,6}/. Case list in data-model.md.

### Evidence

`.autonomy/evidence/MG-838/ledger-diff.md` (the three reports), `.autonomy/evidence/MG-838/parity.md` (each ported
command, its test and result, plus the `ctest -N` name diff), and the command, exit code, log sha256 and revision of
the named-test and full Release runs.

## Assumptions

- A1: the test clock: `ledger.py` is driven through `fixed_now.py` rather than edited, so the live script is unchanged
  until the cutover; `mg_ledger` reads `MG_LEDGER_NOW` directly (an unset or empty value means the real clock).
- A2: `extend` is proven on rounds 4, 5 and 6 with the real ledger (refusals, manifest check and write) and on a
  planted pre-Round-6 copy (the real ledger cut to 643 records without `round6` and `round6_amendments`) for the
  append path; `amend-round4/6` stay in ledger.py (not in this feature's scope).
- A3: Python's argparse prefix matching and help output are not reproduced (spec Assumptions); stderr is not compared.
- A4: `record`'s manifest path is resolved like `Path.resolve()` (`std::filesystem::weakly_canonical`) and made
  relative to the canonical root; outside the root is the Python `ValueError` (exit 1).
- A5: `set`'s refusals are the validator's messages for that feature; the full validator of MG-837 runs on the
  edited document as in Python.
- A6: MG-836's `tools/repo_check` text, SHA-256 and process helpers overlap tools/ledger's; consolidation is left to a
  later feature (lead instruction), noted here only.

## Known issues

- K1 (from MG-837 K1/K2): git arguments with `"` or `%` cannot be passed on Windows; Unicode classes are approximated
  for rare scripts.
- K2: a ledger value Python would fail to encode (lone surrogates in `canon()` for the extend digest) makes both tools
  stop, but the C++ message on stderr differs.
- K4 (analyze I1, LOW): case counts per test are 20 (record and extend), 15 (set and wording) and 8 (lint), not
  "15 to 20" each.
- K5 (analyze I2, LOW): planted targets of the lint cases are listed in each case file, not all in data-model.md.
- K3: the slot builds and tests Release only; Debug and core presets are covered by the lead's gate and CI (B6).
- K6 (implement, LOW): where Python raises with an exception text (unreadable or invalid manifest, STALE checks of
  `wording`), `mg_ledger` prints an approximate reason on stderr; exit code and stdout are equal (stderr is not compared).
- K7 (implement, LOW): `record` resolves the manifest and the root (`weakly_canonical`) and compares path components
  exactly; Python's `relative_to` ignores letter case on Windows, so a case difference left after resolving would be
  accepted by ledger.py and refused (exit 1) by `mg_ledger`. No case hits it; the gate passes the root's own spelling.
- K8 (implement): the recorded MG-836 gate manifest already starts with a UTF-8 BOM (PowerShell-written), so every
  record case reads a BOM manifest; case 05 strips it and writes exactly one, so it stays a BOM case if the gate later
  writes without one.

## Project Structure

### Documentation (this feature)

```text
specs/838-mg-838-mg-ledger-record-set-extend-wording-and-lint/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/mg_ledger-cli.md
├── checklists/
└── tasks.md
```

**Structure Decision**: single tool under `tools/ledger/`, tests under `tests/ledger_cpp/`.

## Complexity Tracking

No constitution violations.
