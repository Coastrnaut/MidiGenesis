# Implementation Plan: studio theory fixtures generate (MG-924)

**Branch**: `feat/mg-924-926-theory-fixtures` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Port the validity.py MG-725 version 1 theory fixture generator (scripts/experiments/validity.py lines 1-1700: plants,
grid search, exhaustive detector, key passages, contradictions, worked examples, note list, SMF and MGL writers, split
plan and set hashes) to one Qt-free mg_core module in src/theory, and expose it as `studio theory fixtures generate`.
The proof is mechanical: the C++ output equals the committed dev files byte for byte and the committed manifest's test
group and set hashes.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset); the reference is Python 3 validity.py (kept until MG-963..965).

**Primary Dependencies**: mg_core only: `mg::Json` (canonical dump: sorted keys, compact or indent-1, shortest
round-trip doubles with `.0`, the same bytes as Python `json.dumps(sort_keys=True)` for this ASCII data),
`mg::RandomStream` (xoshiro256**, bit-identical with stats.RandomStream), `sha256Hex` (core/project.h).

**Storage**: files: `DIR/<split>/<pid>.{notes.json,label.json,mid,mgl}`.

**Testing**: `mg_core_tests` program `r7_theory_fixtures_v1_check` (CTest core.r7_theory_fixtures_v1) and a cmake -P
CLI test (cli.r7_theory_fixtures_generate); both registered from tests/r7/theory_fixtures/tests.cmake, included by one
line each from tests/core/CMakeLists.txt and tests/cli/CMakeLists.txt (keeps the shared lists' diffs to one line).

**Target Platform**: Windows x64 (run of record); portable C++ (no platform calls) for the Linux groups.

**Project Type**: library module + CLI command in the existing studio command table.

**Performance Goals**: test split (9,216 passages, 36,264 files) in under 10 minutes; up to 4 worker threads.

**Constraints**: byte identity; no product theory checker, key estimator, cadence or voice-leading code (I1); no clock,
host or absolute path in results; seeded draws only; Qt-free.

**Scale/Scope**: ~1,500 lines of C++ for the generator, ~250 for the command, two tests.

## Constitution Check

- I. Native Windows toolchain: MSVC + CMake presets, no new dependency. PASS
- II. Local-first, offline, deterministic core: Qt-free mg_core, no network, seeded RandomStream, byte-identical
  output for any thread count. PASS
- III. Modular engines: new self-contained module `theory/fixtures_v1`; product checkers untouched and not linked by
  the generator's sources (include graph checked by G5b's governance test). PASS
- IV. Verified MIDI correctness: the SMF writer is the frozen fixture layout, checked byte-for-byte against the
  committed .mid files. PASS
- V. Test-first, evidence-backed: the equivalence test is the acceptance; equivalence log in the spec folder. PASS
- VI. Honest quality: no new claim; a different byte is a defect. PASS
- VII. Provenance and license: no copied music; passages are constructed. PASS

## Project Structure

### Documentation (this feature)

```text
specs/924-mg-924-studio-theory-fixtures-generate/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/theory-fixtures-generate.md
├── checklists/  tasks.md  equivalence-log.md
```

### Source Code

```text
include/midigenesis/theory/fixtures.h      # public API of the fixture generator (no checker headers)
src/theory/fixtures_v1.cpp                 # the port: plan, plants, search, detector, key passages, writers
src/cli/studio_theory_fixtures.cpp         # `studio theory fixtures ...` handlers and catalog rows
src/cli/studio_core.h, studio_commands.cpp # one declaration and one registration call
tests/r7/theory_fixtures/                  # r7_theory_fixtures_v1_check.cpp, theory_fixtures_cli.cmake, tests.cmake
docs/lab/reference/cli/command-catalog.md, scripts/experiments/studio.py (generated blocks regenerated)
```

**Structure Decision**: one generator translation unit mirrors validity.py's single-file layout so a reviewer can read
both side by side; the studio handler is a new studio_*.cpp file (globbed, no CMake edit).

## Complexity Tracking

None.
