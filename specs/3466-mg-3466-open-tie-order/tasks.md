# Tasks: Sorts with real ties get a stated order (MG-3466)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stated-order.md
**Tests**: requested (FR-008).

## Phase 1: Setup

- [X] T001 Add RESUME.md with the divergence note on MG-2769 (pending; its review list is on this branch) in specs/3466-mg-3466-open-tie-order/RESUME.md

## Phase 2: Foundational

- [X] T002 [P] Declare `albumMotifRetrograde` in include/midigenesis/analysis/album_motif_map.h and use it in src/analysis/album/album_motif_map.cpp with `std::stable_sort` by start and the note "equal new starts keep the prime order"
- [X] T003 [P] Declare `labTopVoice` in include/midigenesis/evolution/lab_commands.h and use it in src/evolution/lab_commands.cpp with `std::stable_sort` (start, pitch desc; first input note kept)
- [X] T004 [P] Declare `SuiteNote` and `suiteNotesInOrder` in include/midigenesis/analysis/transform_suite.h; src/analysis/transform_suite.cpp sorts by onset, pitch, duration, velocity

## Phase 3: User Story 1 - same result on every platform (P1)

- [X] T005 [P] [US1] src/generators/semantic_diversity.cpp: `std::stable_sort` with the note "the last input note of one onset and pitch gives velocity and duration"
- [X] T006 [P] [US1] src/analysis/originality_screen.cpp: rows add sourceIndex and refLine after the old keys
- [X] T007 [P] [US1] src/mgl/decompiler.cpp: sections by start bar, bars, type, energy, tension; chord pieces by start, duration, symbol, root, pitch classes, bass
- [X] T008 [US1] tests/core_standalone/order_sites.tsv: replace the seven open-tie rows with closed rows (no MG-3466 open note, no "not allocated")
- [x] T009 [US1] tests/core_standalone/tie_order_check.cpp: modes motif, originality, suite, lab, semantic, sections, chords, each with 40 tied items and a written-out expectation (originality: 40 transposed lines of one source and track, so the overlap ties and the passage spans show the order); register backlog.mg3466.<mode> in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - changed outputs are named (P2)

- [x] T010 [US2] Build mg_core_tests; run `^backlog\.mg3466\.`, `^core\.unspecified_order` and the touched areas' tests; list any changed golden with old and new hash and reason in RESUME.md; plant a fault (one site back to `std::sort` by the old key) and see its mode fail

## Dependencies

T002-T004 before T009; T005-T007 independent; T008 after all code edits; T010 last.
