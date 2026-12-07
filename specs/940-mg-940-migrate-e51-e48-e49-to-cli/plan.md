# Implementation Plan: Migrate E51, E48 and E49 to the CLI with equivalence proofs

**Branch**: `feat/mg-940-941-migration-wave4` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/940-mg-940-migrate-e51-e48-e49-to-cli/spec.md`

## Summary

E51 (289 lines), E48 (288) and E49 (208) become Python step lists over the old studio calls, plus one declared
`theory fixtures generate --split test` call for E51's test split; each writes steps.json (shared design D2) and calls
`mg_evidence entry analyze --entry Exx`. The C++ analyses (e51.cpp, e48.cpp, e49.cpp in tools/evidence/entries) rebuild
every run file byte for byte. E51 runs the generator-side exhaustive detector and match key in process (mg_core
theory fixtures, MG-924, independent of the product checker) and reads the Python reference's findings as listed run
files; E51's kappa keeps the entry's local formula inside the shared cluster bootstrap. E48 keeps the recorded-corpus
loader and the text assembly of checked files in its step list. E49 keeps its adaptive successive-seed loop in its
step list. Equivalence on D (E51), S (E48, E49) and P planted roots; reports equivalence/e51.md, e48.md, e49.md.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset); Python 3.12 step lists
**Primary Dependencies**: M1 entry common code (tools/evidence/entries/entry.*, recorded.*, pyjson.*), mg_core
experiment_stats (wilson, clusterBootstrapCi, ruleOfThree), mg_core theory fixtures (detect, match key, notes document
reader), MG-909 recording step, MG-907 `mg_evidence equiv`, studio `theory fixtures generate` (MG-924) and `validity
critique-set write` (MG-927, S inputs only)
**Storage**: run-folder files
**Testing**: CTest `research.r7_equiv_e51|e48|e49` (shared M4 test program with MG-941); `research.r6_e51|e48|e49`
(old tests, load path only)
**Target Platform**: Windows x64 runs of record; portable C++ (Linux seam rules: no `_WIN32` outside seams)
**Project Type**: CLI tooling plus experiment scripts
**Performance Goals**: each bounded equivalence run within 900 s (ctest `--timeout 900`)
**Constraints**: byte-identical files; Qt-free; offline, no provider or paid call; no registered inputs; never the
holdout or its backup (searches prune out/r6-holdout first); no attribution lines or home paths in committed files
**Scale/Scope**: three step lists of about 70-115 lines; e51.cpp ~450, e48.cpp ~300, e49.cpp ~250 lines

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass: MSVC/CMake presets, no MinGW |
| II Offline, deterministic core | pass: seeded bootstrap generator, no network, no provider |
| III Modular, safe integrations | pass: mg_evidence links mg_core only; mg_core stays Qt-free |
| IV Verified MIDI correctness | pass: no SMF logic moves; E49 roundtrip stays in the studio |
| V Test-first, evidence-backed | pass: pinned, refusal, override, key-presence, raise-class, failing-verdict and equivalence tests |
| VI Honest quality | pass: S estimates never reported; mock arm labelled mock |
| VII Provenance/licence | pass: no copied music; MIT kept |

Post-design re-check: pass (no new dependency; the independent reference stays outside the product).

## Project Structure

### Documentation (this feature)

```text
specs/940-mg-940-migrate-e51-e48-e49-to-cli/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/entries-e51-e48-e49.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tools/evidence/entries/e51.cpp, e48.cpp, e49.cpp   # new
tools/evidence/entries/entry.cpp                   # one registration line each
tools/evidence/CMakeLists.txt                      # adds the sources
scripts/experiments/e51/analysis.py, e48/analysis.py, e49/analysis.py   # step lists
tests/evidence/entries/m4/                         # shared M4 tests (with MG-941), fixtures, equiv cmake
tests/r6/e51, e48, e49 test files                  # load path only
docs/lab/engineering/rounds/round7/equivalence/e51.md, e48.md, e49.md
```

**Structure Decision**: M4 tests live in tests/evidence/entries/m4/ (one program `test_m4_entries.cpp`, per-entry
fixture folders, one `equiv.cmake`), registered from one include line, disjoint from M1-M3 folders (research W8).

## Complexity Tracking

No constitution violation.
