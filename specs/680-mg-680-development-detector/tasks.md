# Tasks: Development detector (MG-680, R6-016)

**Input**: spec.md, plan.md, data-model.md, contracts/development-report.md, quickstart.md
**Tests**: required (test-first). Named test: `core.r6_development_detector`.

## Phase 1: Setup

- [X] T001 Register CTest `core.r6_development_detector` (mg_core_tests runner `r6_development_detector_check`, args `${MG_FIXTURE_DIR}` and `tests/r6/transforms/labels`, PASS_REGULAR_EXPRESSION `r6_development_detector_check: OK`) in tests/core/CMakeLists.txt
- [X] T002 Declare the public surface (schema id, `DevelopmentOptions` with FR-004 defaults, `DevelopmentOccurrence`, `DevelopmentReport`, `detectDevelopments`, `developmentReportJson`, `developmentTypes`) in include/midigenesis/analysis/development_detector.h

## Phase 2: Foundational

- [X] T003 Add a stub `detectDevelopments` returning an empty report in src/analysis/metric_development.cpp so the test compiles and fails (red)

## Phase 3: User Story 1 - find developed occurrences and name their type (P1)

**Goal**: typed occurrences with location and size. **Independent test**: hand-built scenarios 1..9 and 4b.

- [X] T004 [US1] Write hand-built scenario checks (exact, transposed, re_rhythmed, augmented 2/1, diminished 1/2, varied with added notes, fragmented with kept notes, reharmonised, absent motif -> only the source, `development.bad_motif`, `development.no_top_voice`) in tests/core_standalone/r6_development_detector_check.cpp; confirm they fail on the stub
- [X] T005 [US1] Implement motif normalisation (highest per onset, 3..64 notes else `development.bad_motif`), top-voice choice (R6-018 rule, else `development.no_top_voice`) and the top-voice line in src/analysis/metric_development.cpp
- [X] T006 [US1] Implement full-length matching (exact, reharmonised, transposed, augmented/diminished with ratio bounds 1/4..4 and one-tick tolerance, re_rhythmed) in src/analysis/metric_development.cpp
- [X] T007 [US1] Implement varied matching (at most one added note before each motif note, at least one added, onset within ppq/4) and fragmented matching (run of >= 2 and < n notes, exact intervals and rhythm) in src/analysis/metric_development.cpp
- [X] T008 [US1] Implement source marking, removal of other candidates overlapping the source span, overlap resolution (matched desc, type order, start asc) and positions (bar, beat, bar_last) in src/analysis/metric_development.cpp
- [X] T009 [US1] Implement `developmentReportJson` per contracts/development-report.md (schema `midigenesis.r6.development_report.v1`, sorted keys) in src/analysis/metric_development.cpp

## Phase 4: User Story 2 - planted developments found by type (P1)

**Goal**: every top-voice planting of the golden set found at its labelled place with the mapped type. **Independent test**: the planted-set part of the test tool.

- [X] T010 [US2] Add the planted-set check to tests/core_standalone/r6_development_detector_check.cpp: compile each frozen song (seed 20261203), regenerate each golden planting with `plantTransform`, check `output_sha256`, run the detector with `source.notes`, require an occurrence in the labelled track with start in [start_tick, end_tick) and the mapped type; inner_voice counted out of scope; refusals skipped; print counts per transform
- [X] T011 [US2] Add the negative control (planted notes deleted -> no occurrence starts in the window) and the determinism check (two report dumps identical) to tests/core_standalone/r6_development_detector_check.cpp
- [X] T012 [US2] Run the planted-set check; fix detector defects (not thresholds tuned to the set beyond FR-004) until 100% of top-voice plantings are found; record any type-equivalence case in plan.md Known issues

## Phase 5: Polish and evidence

- [X] T013 Build agent-ninja-release (build token, below-normal, -j 8)
- [X] T014 Test-count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_development_detector)"` gives Total Tests: 1; run the named test and record its runtime (plan target under 60 s)
- [X] T015 Merge main, rebuild, run the full Release ctest (`--timeout 900`); the core-release build and tests are the lead gate's (B6)
- [X] T016 Write evidence (command, exit code, log sha256, revision) under .autonomy/evidence/MG-680/
- [X] T017 Confirm `grep -c "\- \[ \]" specs/680-mg-680-development-detector/checklists/*.md` prints 0 per file; final report (P9)

## Dependencies

T001-T003 before US1; US1 (T004-T009) before US2 (T010-T012); Phase 5 last. Tasks touch the same two files, so no [P].

## Implementation strategy

MVP = US1 (typed detection on hand-built songs); US2 proves the ledger acceptance on the frozen planted set.
