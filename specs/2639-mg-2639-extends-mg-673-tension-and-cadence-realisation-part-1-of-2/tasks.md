# Tasks: Cadence evidence in the compile result (MG-2639, part 1)

**Input**: spec.md, plan.md, data-model.md, contracts/cadence-evidence.md
**Tests**: requested (core.mg2639_cadence_evidence)

## Phase 1: Setup

- [x] T001 Confirm core.r6_cadence_realised and core.r6_tension_realised pass before the change (tests/core/CMakeLists.txt)

## Phase 2: Foundational

- [x] T002 Add `cadenceDecidingNote(notes, cp, role)` in include/midigenesis/mgl/directives.h and src/mgl/directives.cpp (line roles: last note starting in the cadence chord, ties by higher pitch; bass: first note, ties by lower pitch; other pitched roles: highest note of the first onset; null when no note or not pitched) and rewrite cadenceMet on top of it with unchanged results
- [x] T003 Add CadenceTrackEvidence, CadenceEvidence (fields of data-model.md; outcome "met" | "missed" | "no_note"; phrase >= 1; bar 1-based), CompileResult::cadenceEvidence and cadenceEvidenceJson to include/midigenesis/mgl/compiler.h

## Phase 3: User Story 1 - See why a cadence counts as realised (P1)

**Independent test**: core.mg2639_cadence_evidence (evidence fields and notes found in the compiled song).

- [x] T004 [US1] Record per cadence point and pitched ENGINE cell the track, outcome and deciding note (tick, pitch, length) next to the MG-673 check in src/mgl/compiler.cpp
- [x] T005 [US1] Build CompileResult::cadenceEvidence after the compile (section and phrase from the arrangement, chord spans for approach and arrival, local key from the compiled song at the cadence bar, realised by the MG-673 rule) in src/mgl/compiler.cpp
- [x] T006 [US1] Implement cadenceEvidenceJson per contracts/cadence-evidence.md in src/mgl/compiler.cpp

## Phase 4: User Story 2 - Constructs are checked on realised events (P1)

- [x] T007 [US2] Write tests/core_standalone/mg2639_cadence_evidence_check.cpp: the planted grid (4 types x 4 keys x 3 leads x 5 seeds); per entry key, section, phrase, bar, chords; each deciding note found in the compiled song; outcomes recomputed from compiled notes equal the reported ones; no-CADENCE plan gives empty evidence; JSON round; prints "mg2639_cadence_evidence_check: OK"
- [x] T008 [US2] Register core.mg2639_cadence_evidence (mg_core_tests driver, PASS_REGULAR_EXPRESSION, TIMEOUT 300) in tests/core/CMakeLists.txt

## Phase 5: Polish

- [x] T009 Add dropped-list / honesty rows when governance requires them
- [x] T010 Build mg_core_tests; run `^core\.(mg2639_cadence_evidence|r6_cadence_realised|r6_tension_realised)$`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007/T008 -> T009 -> T010.

## Implementation Strategy

MVP = US1 + US2 together (the test is the AC-2 evidence).
