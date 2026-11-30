# Tasks: MG-224 Phrase architecture

**Input**: `specs/224-mg-224-phrase-architecture/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-224`)

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_phrase_architecture.cpp`: plan table for 8 structures x unit sizes 1-3 (totals, phrase lengths, cadence sequences, contiguous units, elision overlap) (SC-001); pairwise-distinct plan signatures (SC-002); `phrase.bad_param` for unit size 0 and 5; realisation cadence and material checks on 5 seeds x 5 contexts (SC-003); predicate matrix over 8 new + `antecedent_consequent`, `call_response`, `question_answer` (SC-004); `phrase.infeasible` for a register without tonic; registry contracts; baseline fingerprints (SC-005)
- [X] T003 Record the failing build in `.autonomy/evidence/MG-224/red-phase-build.log`

## Phase 3: User Story 1 - Plans (P1)

- [X] T004 [US1] Declare `Structure`, `Function`, `Cadence`, `Unit` (startBar >= 0, bars >= 1, material 0/1/2/-1, transpose, cadence, elided), `PhraseSpan`, `PhrasePlan` (unitBars 1..4) and `makePlan` in `include/midigenesis/generators/phrase_architecture.h`
- [X] T005 [US1] Implement `makePlan` for the eight layouts of the spec clarifications in `src/generators/phrase_architecture.cpp`

## Phase 4: User Story 2 - Realisation (P1)

- [X] T006 [US2] Implement material generation (basic, contrasting, new idea), continuation via MG-223 `fragment`, sequences, returns, cadences (held / elided, PAC step approach) and `phrase.infeasible` in `src/generators/phrase_architecture.cpp`

## Phase 5: User Story 3 - Strategies (P2)

- [X] T007 [US3] Implement `registerPhraseArchitectureStrategies` (8 `phrase_*` strategies tiling plans, `unit_bars` [1,4] default 2) and append the call in `src/generators/catalog.cpp`
- [X] T008 [US3] Regenerate `docs/catalog/fixtures.json` and `docs/catalog/strategies.md`; update `cli.catalog` to `145 strategies` in `tests/CMakeLists.txt`

## Phase 6: Polish

- [X] T009 Debug/Release/core builds and CTest with logs in `.autonomy/evidence/MG-224/`
- [X] T010 Commit `feat(mg-224): ...`

## Dependencies

Serial: T001 -> ... -> T010 (shared files and build).

## Implementation strategy

MVP = US1 plans (pure data, fully testable), then realisation and strategies.

## Phase 7: Convergence

- [X] T011 CRITICAL: escalate the stale studio assertion `engineCount() == 118` (tests/gui/test_studio.cpp:316, outside write scope; actual 145) in `.autonomy/evidence/MG-224/notes.txt` and the final report per Constitution V (contradicts)
- [X] T012 Record in `specs/224-mg-224-phrase-architecture/spec.md` Edge Cases that an authentic cadence directly after a half-cadence bar (rounded phrase and truncation at unit size 1) arrives V-I without stepwise approach, per FR-003 (contradicts)
- [X] T013 Assert the recommended cadence-harmony metadata in `tests/unit/test_phrase_architecture.cpp` planTable per plan data model (partial)
