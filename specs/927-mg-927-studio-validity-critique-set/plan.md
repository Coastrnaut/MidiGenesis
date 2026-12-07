# Implementation Plan: `studio validity critique-set write|check` (MG-927)

**Branch**: `feat/mg-927-929-validity-sets` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

The MG-701 critique validation set generator and check move from `scripts/experiments/validity.py` (critique part)
into the Qt-free core: `mg::analysis::critiqueset` builds the 600 statements, the README and the manifest from the
facts and template bytes with the same seeded stream (`mg::RandomStream`, xoshiro256** seed 20261203), and writes them
with a Python-compatible JSON writer (`json.dumps` layout: `", "`/`": "` separators, `indent=1`, `ensure_ascii=False`,
`repr` floats). The check regenerates and diffs line by line, re-hashes the manifest's files and applies the statement
rules of `crit_statement_problems` with the Python wording. Two studio commands (`validity critique-set write`,
`validity critique-set check`) wrap it. A new list-driven CTest `governance.r7_generator_independence` (cmake -P) walks
the transitive repository include graph and the named symbols of each listed generator and fails on a forbidden hit;
self-test cases plant an include and a symbol. Tests: `core.r7_critique_set` (in-process, committed set and planted
copies), `cli.r7_critique_set` (midigenesis_ws, write byte equality and check outcomes), and the governance test.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (`mg::Json` parse, `mg::RandomStream`, `sha256Hex`, `readText`), studio command
library mg_studio_cli (both hosts)
**Storage**: files only: write puts three files in `--out`; nothing in any workspace
**Testing**: CTest `core.r7_critique_set` (mg_core_tests program), `cli.r7_critique_set` (cmake -P through
midigenesis_ws), `governance.r7_generator_independence` (cmake -P)
**Target Platform**: Windows x64 (Linux build later through L1; no platform code here)
**Project Type**: core library module + studio CLI commands + governance check
**Performance Goals**: write and check each well under 1 s for 600 statements
**Constraints**: Qt-free core; no process launch; no clock, host or absolute path in results; generator includes no
checker/fault header; Python scripts untouched
**Scale/Scope**: about 700 lines C++, 250 lines tests, 120 lines CMake

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++/CMake only |
| II Offline, deterministic core | pass: seeded stream, no network, Qt-free, same bytes every run |
| III Modular engines | pass: new analysis module, no engine touched |
| IV Verified MIDI correctness | n/a: no MIDI written |
| V Test-first, evidence | pass: byte equality with the committed set, planted cases, equivalence log |
| VI Honest quality claims | pass: labels by construction only; independence check |
| VII Provenance, privacy | pass: no paths or host data in results; MIT preserved |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/927-mg-927-studio-validity-critique-set/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, equivalence.md
├── contracts/critique-set-cli.md
├── checklists/requirements.md, checklists/review.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/py_json.h        # Python json.dumps-compatible writer, repr floats, key order scan
src/analysis/py_json.cpp
include/midigenesis/analysis/critique_set.h   # generate, readme, outputs, check problems
src/analysis/critique_set.cpp
src/cli/studio_validity_sets.cpp              # validity critique-set write|check (catalog, schemas, examples)
src/cli/studio_core.h, src/cli/studio_commands.cpp   # registration line
tests/r7/validity_sets/validity_sets.cmake    # test registration (included by tests/CMakeLists.txt)
tests/r7/validity_sets/critique_set_check.cpp # core.r7_critique_set
tests/r7/validity_sets/critique_set_cli.cmake # cli.r7_critique_set
tests/governance/r7_generator_independence.cmake  # governance.r7_generator_independence (list-driven)
docs (generated): docs/lab/reference/cli/command-catalog.md, scripts/experiments/studio.py api block
```

**Structure Decision**: the generator lives in its own translation unit `critique_set.cpp`, not in
`critique_faults.cpp` (the inventory's suggested home), because I3 forbids any dependency on the critique fault code;
the independence check lists `critique_set.cpp`, `critique_set.h` and `py_json.*`.

## Complexity Tracking

No constitution violation.
