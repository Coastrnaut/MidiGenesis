# Implementation Plan: mg_repo_check skeleton, portable helper layer and the first three checks

**Branch**: `feat/mg-836-repo-check-skeleton` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/836-mg-836-mg-repo-check-skeleton-portable-helper-layer-and/spec.md`
(MG-836, R6-260, theme T34; kind build; offline, 0 USD).

## Summary

Create the Qt-free, portable C++20 development program `mg_repo_check` in a new top-level `tools/` folder, with a
shared helper layer (root discovery, file list, Markdown link/anchor/table parsing, broken-link finder, JSON through
the core's Qt-free reader, defect reporter, planted-case support) and one source file per check that registers its
own subcommand. A CMake function `mg_add_repo_check` (cmake/MidiGenesisRepoCheck.cmake) registers a check under a
CTest name through a portable `cmake -P` driver that writes the `git ls-files` list. Port `scripts/scope_check.py`,
`scripts/edit_paths_check.py` and `scripts/artwork_check.py` as `active-scope`, `edit-paths` and `artwork`, keeping
`governance.active_scope`, `governance.active_scope_negative`, `governance.edit_paths`,
`governance.edit_paths_negative` and `docs.artwork`. Parity is recorded before the Python files are deleted (same
commit as the registration switch). Two new tests: `governance.r6_repo_check_helpers` and
`governance.r6_repo_check_batch_parity`.

## Technical Context

**Language/Version**: C++20 (MSVC today; standard library only so the tool builds with any C++20 compiler), CMake 3.25

**Primary Dependencies**: `mg_core` for `include/midigenesis/core/json.h` only (clarification Q1); no Qt

**Storage**: files only: per-batch parity records `tests/repo_check/parity/<batch>.json`, the configure-time
registration list `<build>/repo_check/registrations.txt`, per-test file lists `<build>/repo_check/<test>.files`

**Testing**: CTest (`add_test` through `mg_add_repo_check`, `PASS_REGULAR_EXPRESSION`, `WILL_FAIL`, `TIMEOUT`); planted
cases in the program's own `--self-test` mode written to temporary directories

**Target Platform**: Windows x64 MSVC today; the tool code and its CMake stay portable to Linux (owner rule)

**Project Type**: development tool (not installed, not part of the product)

**Performance Goals**: each check finishes within the CTest TIMEOUT of 300 s; the full tree scan in seconds

**Constraints**: no `windows.h`, COM, .NET, Win32 calls, `cmd` or `powershell` in the tool or its CMake; the C++
code starts no process; offline; no download; mg_core stays Qt-free; no `src/` change

**Scale/Scope**: 4 subcommands (`active-scope`, `edit-paths`, `artwork`, `batch-parity`) plus the built-in
`self-test` and `list`; later batches R6-268..R6-280 add about 75 subcommands

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: built by the existing MSVC presets; portable code is a superset requirement |
| II Offline core, Qt-free | Pass: the tool links only mg_core (Qt-free) and the standard library; no network |
| III Modular | Pass: new `tools/` tree; no product module changes |
| IV MIDI correctness | n/a |
| V Test-first, evidence | Pass: self-test cases written before each check body; parity and name diff recorded under `.autonomy/evidence/MG-836/` |
| VI Honest claims | Pass: parity is measured by running both implementations |
| VII Provenance | Pass: original code, MIT; no third-party code |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/836-mg-836-mg-repo-check-skeleton-portable-helper-layer-and/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md        # subcommand, exit-code, output and parity-record contract
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
CMakeLists.txt                       # include(MidiGenesisRepoCheck); add_subdirectory(tools) when tests are built
cmake/MidiGenesisRepoCheck.cmake     # mg_add_repo_check(); registration list written at the end of configure
cmake/RepoCheckDriver.cmake          # cmake -P driver: git ls-files -> list file, then runs mg_repo_check
tools/CMakeLists.txt                 # add_subdirectory(repo_check)
tools/repo_check/
├── CMakeLists.txt                   # mg_repo_check executable; checks/*.cpp picked up by glob
├── repo_check.h                     # Context, Check registration, helper declarations
├── main.cpp                         # argument parsing, `list`, `self-test`, dispatch
├── helpers/
│   ├── registry.cpp                 # the subcommand table (static self-registration)
│   ├── paths.cpp                    # root discovery, UTF-8 path conversion, Python-compatible suffix and splitlines
│   ├── files.cpp                    # file list (list file or pruned walk), text reading
│   ├── markdown.cpp                 # links, heading anchors, tables, broken-link finder
│   ├── report.cpp                   # defect reporter
│   └── selftest.cpp                 # temporary trees, case recorder, helper self-tests
├── checks/
│   ├── active_scope.cpp             # port of scripts/scope_check.py
│   ├── edit_paths.cpp               # port of scripts/edit_paths_check.py
│   ├── artwork.cpp                  # port of scripts/artwork_check.py
│   └── batch_parity.cpp             # governance.r6_repo_check_batch_parity
└── data/removed-model-terms.txt     # the MG-138 term list (one source for active-scope and docs_check.py)
tests/CMakeLists.txt                 # + include of tests/repo_check/CMakeLists.txt
tests/repo_check/
├── CMakeLists.txt                   # area list: helpers + batch parity; includes batches/*.cmake (sorted glob)
├── batches/r6-260.cmake             # this batch's registrations
└── parity/r6-260.json               # this batch's parity record
```

Deleted in the switch commit: `scripts/scope_check.py`, `scripts/edit_paths_check.py`, `scripts/artwork_check.py`,
`tests/scripts/test_scope_check.py`, `tests/scripts/test_edit_paths_check.py` (the five Python registrations in
`tests/governance/CMakeLists.txt` and `tests/shell.cmake` are removed in the same commit).
Edited for the switch: `scripts/docs_check.py` and `tests/scripts/test_docs_check.py` (read the term data file),
`scripts/guide_facts_check.py`, `scripts/threat_check.py`, `scripts/round3_guides_check.py` (static test-name readers
also recognise `mg_add_repo_check(NAME ...)` and read `tests/repo_check/**/*.cmake`),
`docs/guides/developer-architecture.md`, `docs/architecture/adr/0008-workspace-single-authority.md` (name the
subcommand). `scripts/repo_files.py` stays (still imported by eight Python files; its walk rules are reproduced by
the C++ file-list helper).

**Structure Decision**: one executable with a static self-registration table. A later batch adds
`tools/repo_check/checks/<name>.cpp`, `tests/repo_check/batches/<batch>.cmake` and
`tests/repo_check/parity/<batch>.json` and edits no shared file, so parallel batches do not conflict (the glob needs
a re-configure, which every slot and gate does).

## Design

- **Registration**: `MG_REPO_CHECK(<ident>, "<subcommand>", "<summary>", run, selfTest)` defines a static registrar
  object in the check's own source file. Objects in an executable's own sources are always linked, so no list is
  edited. Duplicate names are refused at start (exit 2).
- **Command line**: `mg_repo_check <subcommand> [--root DIR] [--files FILE] [--self-test] [check args]`;
  `mg_repo_check list`; `mg_repo_check self-test [--root DIR]` runs the helper cases plus every check's planted cases
  and prints `repo_check self-test: OK (<n> cases)`. `--root` defaults to the discovered root of the current folder.
- **Root discovery**: walk up from a start folder to the first folder holding `CMakePresets.json`.
- **File list**: `--files FILE` holds NUL- or newline-separated repository-relative paths (as written by
  `git -c core.quotepath=off ls-files -z --cached --others --exclude-standard`); missing files are dropped; result
  sorted. Without `--files`: a walk pruning `.git`, `node_modules`, `__pycache__`, `.venv`, `venv`, `.vs`,
  `.mypy_cache`, `.pytest_cache` at any depth and `build`, `out`, `.claude` at the top (the rules of
  `scripts/repo_files.py`).
- **Text rules for parity**: UTF-8 bytes; lines split exactly as Python `str.splitlines()` (LF, CR, CRLF, VT, FF,
  FS, GS, RS, NEL, LS, PS); suffix as Python `PurePath.suffix`; ASCII lower-casing (all terms are ASCII).
- **Markdown helper**: inline links `[text](target)` and images outside code fences and code spans, with line
  numbers; heading anchors in the GitHub style (lower case, punctuation removed except `-` and `_`, spaces to `-`,
  duplicates get `-1`, `-2`); explicit `<a id="...">` anchors; table rows as cell vectors; `brokenLinks(root, page)`
  reports a relative target whose file is missing and a `#anchor` missing in the target page; external
  (`scheme:`) links are skipped.
- **Reporter**: collects defect lines; `DEFECT <file>:<line> <text>` for the helper format; ported checks print their
  historical formats (`SCOPE ...`, `ERROR ...`) so verdicts stay identical. Exit 0 none, 1 defects, 2 errors.
- **CTest driver** (`cmake/RepoCheckDriver.cmake`, run with `cmake -P`): when the test needs files and git was found
  at configure time, `execute_process(git ... ls-files ... OUTPUT_FILE <list>)`; then
  `execute_process(<exe> <check> --root <src> [--files <list>] <args>)` with output passed through; a non-zero exit
  ends the driver with `message(FATAL_ERROR)` (exit 1). The negative tests and the self-test call the program the
  same way without a file list.
- **`mg_add_repo_check(NAME <ctest name> CHECK <subcommand> [ARGS ...] [WILL_FAIL] [FIXTURE <dir>]
  [PASS_REGULAR_EXPRESSION <rx>])`**: `FIXTURE` runs on that folder as root without a file list; `WILL_FAIL` sets the
  property; `PASS_REGULAR_EXPRESSION` keeps a ported test's pass expression; TIMEOUT 300; appends
  `<name>\t<check>` to a global property that a deferred call (`cmake_language(DEFER DIRECTORY <top> ...)`) writes
  to `<build>/repo_check/registrations.txt` after all lists are read.
- **active-scope**: same TERMS (from the data file), INCLUDE_DIRS, INCLUDE_FILES, TEXT_SUFFIXES, ALLOWLIST and
  `/build/` and `.claude/` filters as `scope_check.py`; EXCLUDED keeps the generated feature-evidence index and
  replaces the two deleted Python files with the term data file. Output `SCOPE <rel>:<n> <term>`, summary as before.
- **edit-paths**: same inventory table parsing, OPERATIONS set, change-kind regex and `ERROR ...` texts (the unknown
  operation message prints the sorted set in Python list form).
- **artwork**: same BANNED suffixes, token icon rules, title, view box, paint and embed regexes, the same sorted
  order and the summary line.
- **batch-parity**: `--registrations FILE [--parity-dir DIR]` (default `<root>/tests/repo_check/parity`); defects
  for a registration without a record, a record test not registered (or registered under another subcommand), a test
  in two records, a case whose old and new verdicts differ, a ported check without a current-tree case, and a
  replaced file that still exists. Output `batch parity: OK (<tests> tests, <records> records)`.

## Assumptions

- Lead convention from this merge: a new repository check is a `mg_repo_check` subcommand, never a new
  `scripts/*.py`; engineering amends the briefs of pending features that name a new non-experiment Python check (for
  example the end-user test-honesty check) to use a subcommand. `scripts/r6/**` stays Python (experiments exception).
- Parity before deletion: the replacement runs beside the old file on the current tree and on every planted negative
  case of its tests (and, for `artwork_check.py`, which had no negative harness, on new planted cases); exit codes and
  defect lines are recorded in `.autonomy/evidence/MG-836/parity.md`; the committed record stores, per case, the exit
  codes and a 16-hex digest of the sorted defect lines (`defects_digest`, sha256 prefix; a 64-hex value would need a pin-manifest entry per batch) (not the lines: planted lines name removed-model terms that the live
  active-scope scan would flag in `tests/`).
- The new tests are `governance.*`, so the core test presets (which exclude `^(governance|docs)\.`) are unaffected;
  the core build also compiles `mg_repo_check` (Qt-free), which the gate's core build covers (B6: not built in the slot).
- Summary counts (files scanned) may differ between the old filesystem walk and the new `git ls-files` list because
  git-ignored files are no longer read (clarification Q2); verdicts and defect lines are what parity compares, and
  the pass expressions do not depend on the counts.
- The new tests do not need Python, so they are registered unconditionally (the old ones sat in `if(Python3_FOUND)`).

## Known issues

- `scripts/repo_files.py` is not deleted: eight Python files still import it; it goes with the last importer.
- The program links all of `mg_core` for the JSON reader; a later feature may split the JSON reader into a small
  library if link time matters.
- Checks registered by a later batch appear only after a re-configure (glob); this is the existing rule for slots
  (`CMAKE_SUPPRESS_REGENERATION`).
- Constitution V names a native Debug build: the slot builds Release only (owner speed rules 2026-11-30/12-04); the
  lead's gate and CI compile Debug.
