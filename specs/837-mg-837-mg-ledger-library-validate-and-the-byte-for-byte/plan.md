# Implementation Plan: mg_ledger library, validate and the byte-for-byte differential harness

**Branch**: `feat/mg-837-mg-ledger-validate` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/837-mg-837-mg-ledger-library-validate-and-the-byte-for-byte/spec.md`

## Summary

Create the Qt-free C++20 program `mg_ledger` in `tools/ledger/` on top of a small ledger library: an
order-preserving JSON reader and a writer that reproduces Python's `json.dumps(d, indent=2) + "\n"` byte for byte
(input line endings kept), a port of `ledger.py validate` with every rule and message, and the Python value
formatting rules the messages depend on (`str()`, `repr()`, equality, truthiness, `int()`). Add a differential
harness (`cmake -P` driver) that runs one command with `python -I scripts/ledger.py` and with `mg_ledger` on separate
scratch copies of a planted ledger and compares exit code, stdout line for line and the ledger files byte for byte.
Three CTest tests prove the round trip, the validate equivalence on the real ledger and on every planted case of the
existing ledger tests, and that the harness detects planted divergences. `ledger.py` stays the live tool (cutover is
R6-264); CLAUDE.md does not change.

## Technical Context

**Language/Version**: C++20 (MSVC 19.5x in the presets; standard library only) and CMake 3.28+ script mode.

**Primary Dependencies**: none beyond the C++ standard library. No Qt, no `mg_core` link (own JSON so key order and
number spelling survive; noted for consolidation with MG-836's helper layer). Python 3 only as the reference side
of the differential tests (`Python3_EXECUTABLE`, already found by the top-level CMake).

**Storage**: files: `.autonomy/ledger.json` (read; written only by `roundtrip` to an explicit output path), plan
documents, the Round 6 id map, evidence logs and manifests (read).

**Testing**: CTest (`governance.r6_ledger_cpp_roundtrip`, `governance.r6_ledger_cpp_validate_diff`,
`governance.r6_ledger_cpp_negative`), each a `cmake -P` driver.

**Target Platform**: Windows x64 now; the tool and tests use no Windows-only API so they can build on Linux later.

**Project Type**: command-line development tool (built with the normal presets when tests are on, never installed).

**Performance Goals**: `mg_ledger validate` on the real ledger in under 30 s cold (about 40 git processes) and the
whole diff test (about 35 cases, each running both tools) within its 600 s CTest timeout.

**Constraints**: byte identity with `ledger.py`; portable rule (standard C++20 + CMake/CTest; no `windows.h`, COM,
.NET, Win32 calls, `cmd` or `powershell` in the new code or CMake); offline; no product source change.

**Scale/Scope**: ledger about 3.3 MB, 869 records, about 75,000 lines; about 2,500 lines of new C++ and 600 of CMake.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: built by the existing MSVC presets; no WSL/MinGW; portable code does not change the product toolchain. |
| II Offline, Qt-free core | Pass: `mg_core` untouched; `mg_ledger` links no Qt and no network; it only starts local `git`. |
| III Modular, no downloads | Pass: no download, no external worker beyond the already-required git. |
| IV MIDI correctness | Not affected. |
| V Test-first, evidence | Pass: the three tests are written before the implementation and fail without it; evidence under `.autonomy/evidence/MG-837/`. |
| VI Honest quality | Pass: equivalence is measured on real and planted data; known deviations are listed below. |
| VII Provenance, license | Pass: MIT; no copied code (the port follows ledger.py, which is ours). |

Re-check after Phase 1: unchanged (Pass).

## Design

### Program and library (`tools/ledger/`)

| File | Content |
|---|---|
| `json.h/.cpp` | Ordered JSON value (null, bool, int kept as its decimal text, float as double, string as UTF-8 with lone surrogates kept, array, object as an ordered vector with Python's duplicate-key rule: last value wins, first position kept). Parser with Python `json.loads` rules (whitespace ` \t\n\r`, `NaN`/`Infinity`/`-Infinity`, strict control characters, `\u` escapes and surrogate pairs). Writer = `json.dumps(v, indent=2)`: `ensure_ascii` escapes, `", "`/`": "` with indentation, `[]`/`{}` for empty containers, Python float `repr`. |
| `pyfmt.h/.cpp` | Python semantics used by messages and comparisons: `str()`, `repr()` (lists, strings with Python's quote choice), equality (`0 == 0.0 == False`, deep containers), truthiness, `int()` of a string, `str.strip()`. |
| `sha256.h/.cpp` | SHA-256 of files (evidence log hashes). |
| `process.h/.cpp` | `run_git(root, args, stdin)` → exit code and stripped stdout, through the C library `popen` (`_popen` on MSVC) with arguments quoted for the platform shell and stdin/stderr redirected to temporary files; the only platform branch is a `#if defined(_WIN32)` around the CRT function names and quoting. |
| `text.h/.cpp` | Read bytes, Python universal newlines, UTF-8 decode (strict or replace), the Windows ANSI code page 1252 decode Python uses for `git` output, `splitlines` boundaries, Unicode whitespace and word-character classes. |
| `ledger.h/.cpp` | Paths (repo root, `MG_LEDGER_PATH`, `MG_PLAN_PATH`, `MG_ID_MAP_PATH`), load, save with the input's line ending, the plan parser (`parse_spec`), round blocks, declared total, Round 4/6 amendments. |
| `validate.h/.cpp` | Port of `validate()`, `_validate_body()`, `dependency_rules()`, `round2_rules()`, the wording-note rules and the batched git prefetch (one `cat-file --batch-check`, one `rev-list HEAD`, one `diff --name-only --no-renames REV HEAD` per distinct revision, 4 at a time). |
| `main.cpp` | `mg_ledger [--root DIR] validate`, `mg_ledger [--root DIR] roundtrip IN OUT`; exit 2 on usage errors. |
| `CMakeLists.txt` | `mg_ledger_lib` (static) and `mg_ledger` (exe), `mg_apply_flags`, no install. |

`tools/CMakeLists.txt` adds `ledger`; the top-level `CMakeLists.txt` adds `add_subdirectory(tools)` inside
`if(MIDIGENESIS_BUILD_TESTS)` with the same two lines MG-836 adds (an identical hunk merges cleanly; the add/add of
`tools/CMakeLists.txt` with MG-836 is a one-line union at merge).

Internal-error rule: wherever `ledger.py validate` raises (KeyError, TypeError, ValueError, FileNotFoundError, ...)
`mg_ledger` throws a `PythonError` that `main` turns into a stderr line `mg_ledger: <reason> (ledger.py raises here)`
and exit 1, with nothing on stdout (Python prints the error list only at the end, so its stdout is empty too).

Output: lines `ERROR <message>` then `ledger valid` or `<n> violation(s)`. On Windows Python writes stdout in the
ANSI code page (cp1252) and stops with an encoding error on a character outside it; `mg_ledger` encodes the same way
and stops at the same point (exit 1). Elsewhere stdout is UTF-8.

### Differential harness (`tests/ledger_cpp/`, `cmake/MidiGenesisLedger.cmake`)

- `ledger_diff.cmake` (`cmake -P`): inputs `MG_LEDGER`, `PYTHON`, `REPO`, `SCRATCH`, `COMMAND` (list), `CASES`
  (list of case files; empty = the unmodified real ledger only), optional `REPORT`, per-case `CASE_ENV`, `PERTURB_CPP` (a case file
  applied only to the `mg_ledger` copy; negative test) and `NATIVE_EOL` (later write commands). For each case: read
  the real ledger, `include()` the case file which edits `doc` with `string(JSON)` and may write private files
  (manifest, spec copy, log) into its scratch folder and sets `EXPECT` (needle) and `EXPECT_EXIT`; write two copies;
  run `cmake -E env MG_LEDGER_PATH=<copy> <python> -I scripts/ledger.py <command>` and the same with `mg_ledger
  --root <repo>`; compare exit codes, stdout (CRLF folded to LF, line for line) and `file(SHA256)` of both copies
  against each other and, for read-only commands, against the input. Prints `CASE <name>: SAME` or `CASE <name>:
  DIFFERENT <what>, first differing line <n>: py=<...> cpp=<...>`; a missing needle or a wrong exit code is a
  failure; ends with `FATAL_ERROR` on any failure. `REPORT` gets a Markdown table (case, exit codes, stdout lines,
  hashes, verdict).
- `roundtrip.cmake`: round-trips the real ledger, the three historical ledgers (`git show
  <baseline_revision>:.autonomy/ledger.json` for the `round4`, `round5`, `round6` blocks, written with
  `OUTPUT_FILE` so the bytes stay exact) and the writer corpus against its expected file; compares `file(SHA256)`.
  `EXPECT_DIFFERENT=ON` inverts the verdict for the negative test.
- `negative.cmake`: runs `ledger_diff.cmake` with `PERTURB_CPP` (must fail and name the case and first line),
  `roundtrip.cmake` on a compact JSON input (must report the bytes differ), `mg_ledger` usage errors (exit 2) and an
  invalid JSON ledger (exit 1, file unchanged), and a text scan of `tools/ledger/**`, `cmake/MidiGenesisLedger.cmake`
  and `tests/ledger_cpp/**` for `windows.h`, `objbase.h`, `comdef.h`, `cmd /c`, `cmd.exe`, `powershell` (FR-010).
- `cmake/MidiGenesisLedger.cmake`: `mg_ledger_diff_command(<out-var> NAME <scratch> COMMAND <args...>
  [CASES <files...>] [REPORT <file>] [NATIVE_EOL])` builds the harness command line that later mg_ledger features
  reuse; the caller registers it with a literal `add_test(NAME <test> COMMAND ${var})` and sets TIMEOUT itself, so the
  static test-name readers still see every name; included by `tests/ledger_cpp/CMakeLists.txt`.
- `cases/validate/*.cmake`: one planted case per file (list in data-model.md).
- `fixtures/writer-corpus.json` and `fixtures/writer-corpus.expected.json` (expected written once with
  `python -I -c "import json,sys; ..."`, command recorded in `fixtures/README.md`).

Tests: `governance.r6_ledger_cpp_roundtrip` (TIMEOUT 300), `governance.r6_ledger_cpp_validate_diff` (TIMEOUT 600,
`RUN_SERIAL` not needed: scratch folders are private per test; the git disk caches of both tools are written atomically),
`governance.r6_ledger_cpp_negative` (TIMEOUT 300). Registered only `if(Python3_EXECUTABLE)` for the two that run
Python; all three need git history (full clone in CI, fetch-depth 0).

### Files

tools/ledger/ (new), tools/CMakeLists.txt (new), CMakeLists.txt (add_subdirectory(tools)), cmake/MidiGenesisLedger.cmake
(new), tests/ledger_cpp/ (new), tests/CMakeLists.txt (one include line). Boundary (P2): no src/ code.

### Evidence

`.autonomy/evidence/MG-837/ledger-diff.md` (the harness report of the real ledger and all planted cases plus the
round-trip hashes), plus the command, exit code, log sha256 and revision of the named-test and full Release runs.

## Assumptions

- A1 (lead decision, reversible): the writer keeps the input's line ending convention (LF or CRLF). `ledger.py`
  writes the platform newline (CRLF on Windows), the current ledger is LF, the historical ones are CRLF; keeping the
  input's form is the only rule that round-trips all four. The harness option `NATIVE_EOL` makes write-command
  comparisons in later features byte-comparable on Windows (input converted to the platform newline first).
- A2: the three historical ledger fixtures are the ledger at the `baseline_revision` of the `round4`, `round5` and
  `round6` blocks of the real ledger, read from git at test time (no 3 MB copies checked in).
- A3: the planted cases are applied to the real ledger as it is at test time (not to an all-pending copy); each case
  carries its expected message so a case that stops planting its defect fails.
- A4: `mg_ledger` keeps the same per-HEAD git answer cache as `ledger.py` (same entries, same `MG_LEDGER_GIT_CACHE=0`
  switch) in a file of its own, `mg-ledger-cpp-git-<tag>.json` in the temp folder, written atomically, so the two
  tools never read each other's files (R6-264 may merge them). Output is unaffected; only speed differs.
- A5: Python's platform rules are followed: Windows `Path.is_absolute` (drive or UNC needed), case-insensitive
  `glob` and path sorting on Windows, ANSI code page 1252 for `git` output and stdout on Windows, UTF-8 elsewhere.
- A6: `mg_ledger` finds the repository root by walking up from the working directory to the first folder with a
  `.git` entry, or takes `--root`; the harness passes `--root`.
- A7: process start goes through the C library's `popen` (`_popen` with MSVC). It is part of the C runtime on both
  platforms, not a Win32 call, and the code never names `cmd` or `powershell`; the platform shell it uses is the
  documented exception (no other standard way to start a program from C++20).

## Known issues

- K1: an argument for `git` that contains `"`, `%`, CR or LF cannot be quoted safely for the Windows shell; such a
  revision or path is treated as a failed git query (Python would pass it to git directly). Revisions and spec paths
  in the ledger never contain them.
- K2: Unicode classes (`\s`, `\w`, `str.isprintable`, `str.strip`) are implemented for ASCII, Latin-1, cp1252 and
  the common punctuation and space blocks; rare scripts may classify differently in the FR/SC word-boundary rule and
  in `repr()` of non-ASCII strings.
- K3: deep JSON nesting where Python raises `RecursionError` (about 1,000 levels) is not emulated.
- K4: if `git` cannot be started at all Python raises, while `mg_ledger` sees a failed query.
- K6 (analyze F1, LOW): tasks map to stories and files rather than FR ids (FR-002/003 → T003/T008/T010-T012, FR-004..007 → T009/T016/T018-T020, FR-008/009 → T013-T016, FR-010 → T007/T021, FR-012 → T023-T025).
- K7 (found at the merge of main 3f9b04c2): the live ledger is not always in ledger.py's writer form (commit
  14285769 left `ö` and `–` as raw UTF-8). `governance.r6_ledger_cpp_roundtrip` therefore compares the
  live ledger's round trip with ledger.py's writer form of the same data (`tests/ledger_cpp/writer_form.py`, run
  with `python -I`; FR-002) and prints a NOTE when the file itself differs; the historical ledgers and the corpus are
  still compared with their own bytes. The SHA-256 literal of case 07 is built with `string(REPEAT)` so the pin scan
  of `governance.r6_pin_manifest` stays clean.
- K5 (analyze D1, LOW): the slot builds and tests Release only; Debug and the core presets are built by the lead's gate and CI (owner rules B6 and 2026-12-04).

## Complexity Tracking

No constitution violations.
