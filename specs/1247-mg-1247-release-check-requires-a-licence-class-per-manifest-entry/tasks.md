# Tasks: Release check requires a licence class per manifest entry (MG-1247)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/licence-classes.md, quickstart.md

## Phase 1: Setup

- [X] T001 Add tools/evidence/licences.h and licences.cpp: class table (`code_mit`, `model_output`, `soundfont_render` with their terms texts from contracts/licence-classes.md), assembly rule (.wav/.flac/.ogg/.mp3 -> soundfont_render; under `model-outputs/` -> model_output; else code_mit), README section text; add to tools/evidence/CMakeLists.txt if not globbed

## Phase 2: Foundational

- [X] T002 Add the licence-map check function in tools/evidence/licences.cpp returning defects `licence_missing`, `licence_unknown`, `licence_extra`, `licence_readme`

## Phase 3: User Story 1 - Every released file states its licence class (P1)

**Independent test**: an assembled three-kind dev release has a `licences` entry per output and the check lists them.

- [X] T003 [US1] In tools/evidence/release.cpp releaseAssemble: write the `licences` map into release-manifest.json and the "## Licence classes" section into README.md
- [X] T004 [US1] In tools/evidence/release.cpp releaseCheck: report `licences` in the check report

## Phase 4: User Story 2 - A file without a class is refused (P1)

**Independent test**: each planted case gives exactly its one defect and outcome `defects`.

- [X] T005 [US2] In releaseCheck call the licence check and add each defect through `bad(code, detail)`
- [X] T006 [US2] In tests/r6/r7/repro_harness.cpp (class Release): strip the declared C++-only differences before the Python comparison; add planted licence cases (missing class, unknown class, extra entry, README missing a class, manifest without a map) run on mg_evidence only, built from the mg_evidence-assembled release

## Phase 5: User Story 3 - The README explains the classes (P2)

- [X] T007 [US3] Planted README case without the section gives `licence_readme` (in T006's case list)

## Phase 6: Polish

- [X] T008 Build mg_evidence and the harness; run `evidence.r7_release` and `^(governance|docs)\.` (run deferred to the final test run: built; the feature's own tests passed on 2026-12-12 before main and integ/build-1000 were merged in; not run on the merged tree; governance and docs checks not run) (met: evidence.r7_release and all 322 governance and docs tests of the preset passed in the gate on 5a4c65af3e, judged by the independent reader 2026-12-23)

## Dependencies

T001 -> T002 -> T003-T005 -> T006/T007 -> T008. MVP: Phases 1-4.
