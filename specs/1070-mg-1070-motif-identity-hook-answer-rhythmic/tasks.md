# Tasks: Motif identity - hook answer, rhythmic variation and phrase ending (MG-1070)

**Input**: Design documents from `specs/1070-mg-1070-motif-identity-hook-answer-rhythmic/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/motif-develop.md, quickstart.md; MG-1059 (makeScopedProposal) and MG-1054 (findings) on the branch
**Tests**: requested (spec Independent Tests); hand tables written before code.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Confirm MG-1059 and MG-1054 are on the branch and green; record `unit.motif_transforms` and the catalog fixture results as the MG-223 baseline

## Phase 2: Foundational

- [X] T002 Declare `SourceSelection` (track, begin < end, optional low/high, voice), `NoteFigure`, `AnswerSpec`, `RhythmRelation`, `EndingSpec` (beats default 2, landing 1..7 or `open`), `RelationPair`, `RelationReport` and the functions of contracts/motif-develop.md in include/midigenesis/generators/motif_develop.h
- [X] T003 Register `core.motif_develop_standalone` in tests/regen_scope.cmake; create tests/core_standalone/motif_develop_check.cpp skeleton printing `motif_develop_check: OK`; add src/generators/motif_develop.cpp to the generators sources
- [X] T004 Implement `figureFromNotes` (MG-223 Figure with degree = note index, exact pitches, scale degrees in the key at each onset, chromatic flags, span = end - begin; highest note per onset by default; empty selection -> `motif.invalid`) and `relationReportText` in src/generators/motif_develop.cpp

## Phase 3: User Story 1 - transposed answer (P1)

**Goal**: an answer keeps the hook's intervals and rhythm. **Independent test**: hand note-pair table.

- [X] T005 [P] [US1] Hand-write tests/core_standalone/motif_develop/pairs_real.txt and pairs_diatonic.txt (4-bar C-major hook at 480 PPQ, real +5 at bar 5, diatonic +3; chromatic source note follows the degree below)
- [X] T006 [US1] Write the US1 cases in tests/core_standalone/motif_develop_check.cpp: pairs equal the tables; the locked hook is unchanged in the `placeDevelopment` proposal result; +24 leaving the Lead range -> `motif.range`; with allowOctave the report states the octave shift; a diatonic answer over a source with a key change takes degrees in the key at each onset
- [X] T007 [US1] Implement `answer` (real / diatonic, range check, whole-octave move towards the range) and `placeDevelopment` (through `edit::makeScopedProposal` with a tick-range scope) in src/generators/motif_develop.cpp
- [X] T008 [US1] Build and run `core.motif_develop_standalone` through the tokens; fix until green

## Phase 4: User Story 2 - rhythmic variation (P1)

**Goal**: each rhythm relation keeps the pitch sequence and span. **Independent test**: worked tick tables.

- [X] T009 [P] [US2] Hand-write tests/core_standalone/motif_develop/ticks_displacement.txt, ticks_dotted.txt, ticks_diminish.txt, ticks_rotate.txt (one-bar phrase, sum of durations and rests = 1920) and ticks_augment.txt (half-bar phrase in a one-bar span, augment 3/2 fits)
- [X] T010 [US2] Write the US2 cases: each relation equals its table and keeps the pitch sequence (cyclically rotated for displacement); augment 3/2 on a full bar -> `motif.overrun` and on the half-bar phrase equal to ticks_augment.txt; one-note source with a two-note relation -> `motif.invalid`; locked note displaced -> `motif.locked`; zero or below-30 duration -> `motif.invalid`; no equal pair for dotted -> `motif.invalid`
- [X] T011 [US2] Add `dottedPairs(const Figure&)` to include/midigenesis/generators/motif_transforms.h and src/generators/motif_transforms.cpp, not listed in `transformCatalog()`
- [X] T012 [US2] Implement `varyRhythm` on the index figure with MG-223 `displace`, `dottedPairs`, `augmentRational`, `diminishRational`, `rotateRhythm`, restoring pitches by index, in src/generators/motif_develop.cpp
- [X] T013 [US2] Run the targeted tests through the test token; fix until green

## Phase 5: User Story 3 - phrase ending with a landing finding (P2)

**Goal**: an alternate ending keeps the earlier notes; the landing is judged from the notes. **Independent test**: met, planted violated, open advisory.

- [X] T014 [P] [US3] Hand-write tests/core_standalone/motif_develop/endings.txt (repeated 2-bar motif, landing degree 1, final 2 beats)
- [X] T015 [US3] Write the US3 cases: notes before the final two beats unchanged; landing 1 -> `motif.landing` hard met; planted last note on degree 2 -> violated with MG-1054 location text; `open` -> advisory
- [X] T016 [US3] Implement `alternateEnding` and `landingFinding` (analysis::Finding, `locateNotes`, `locationText`) in src/generators/motif_develop.cpp
- [X] T017 [US3] Run the targeted tests through the test token; fix until green

## Phase 6: Polish

- [X] T018 MG-223 parity (FR-007, SC-004): rerun `unit.motif_transforms` and the catalog fixtures; results equal the T001 baseline
- [X] T019 Save evidence/motif-develop-ctest.log in this feature folder
- [X] T020 Run `^(governance|docs)\.`, governance.r8_module_edges and the core touched-area tests through the test token (known integ failures excepted)

## Dependencies

MG-1059 + MG-1054 -> T001 -> T002-T004 -> US1 -> US2 -> US3 -> Polish. MG-1071 depends on T004, T007 and T016.

## Parallel examples

- The hand tables T005, T009, T014 can be written together; T011 beside T010.

## Implementation strategy

MVP = US1 (answer); then US2, US3; each ends with a green targeted run and a commit.
