# Tasks: Engine, analyzer and export metamorphic suite (MG-715)

**Input**: specs/715-mg-715-engine-analyzer-and-export-metamorphic-suite/
**Tests**: the feature is test suites (core.r6_mt_engines, core.r6_mt_analyzers, core.r6_mt_export)

## Phase 1: Setup

- [X] T001 Register the three check programs and ctests in tests/core/CMakeLists.txt (mg_test_program into mg_core_tests, link mg_core, mg_apply_flags; PASS_REGULAR_EXPRESSION "<check>: OK", TIMEOUT 600; analyzers and export get the R6-004 songs dir; every test gets its verdicts.json path)

## Phase 2: Foundational

- [X] T002 Write tests/r6/metamorphic/mt_verdicts.h: Verdict {component, relation, verdict in "holds | fails | not_declared | not_checkable", cases, applied, inapplicable {reason: count}, counterexample (required when fails), reason (required when not_declared or not_checkable)}; the verdict rule (not_declared, else not_checkable when applied is 0, else fails at the first mismatch, else holds); table JSON (schema midigenesis.r6.metamorphic_verdicts.v1, sorted by component then relation, dump(2), LF); compare with the record naming missing, extra and differing verdicts; planted-mismatch self-check (one verdict flipped in memory must be refused); `--write`

## Phase 3: User Story 1 - engine verdicts (P1)

- [X] T003 [US1] Write tests/r6/metamorphic/engines/engines_check.cpp: every enabled engine of GeneratorRegistry::builtin() on catalogFixtureInput / catalogFixtureContext with kCatalogFixtureSeed; context transposed by k in {+3, -5} (key tonic, chord roots, bass, pitch classes, symbols); transpose_equivariant (range moved by k; onset, duration, velocity equal, pitch + k, same order) and register_after_transpose (range unchanged; all notes in [low, high]); drum engines not_declared; engine errors are fails with the error code; base pitches leaving 0..127 after +k are inapplicable
- [X] T004 [US1] Generate tests/r6/metamorphic/engines/verdicts.json with --write, review the failing verdicts, run core.r6_mt_engines

## Phase 4: User Story 2 - analyzer verdicts (P1)

- [X] T005 [US2] Write tests/r6/metamorphic/analyzers/analyzers_check.cpp: the 24 R6-004 songs plus mrtest::emptyLeadScore; mr::transpose (+3, -5) and mr::shiftTime bars (+1, +4); key_estimate.notes_only and .shipped (tonic + k same scale, tie/undefined preserved; unchanged under shift), chord_labels (labelSpan per bar 0..last-onset bar in the notes-only key: status, roman, root + k; bar b -> b + n), section_boundaries (songContrastSegments: unchanged / start + n), motif_finder (detectDevelopments with the first 6 notes, highest per onset, of the first non-drum track with >= 6 notes: start ticks and types unchanged / + shift ticks); inapplicable cases counted by reason
- [X] T006 [US2] Generate tests/r6/metamorphic/analyzers/verdicts.json with --write, review, run core.r6_mt_analyzers

## Phase 5: User Story 3 - export verdicts (P2)

- [X] T007 [US3] Write tests/r6/metamorphic/export/export_check.cpp: smf_round_trip under channel_remap (rotation 3, swap 0<->1, channel 10 fixed) and track_reorder (rotation 1, reversal) comparing imported tracks (channel permuted, notes start/duration/pitch/velocity equal, order permuted); mgl_compile under enharmonic_respell (full; SMF bytes equal, every song counted) and section_reorder (rotation by 1 with section 0 fixed; compiled section labels in declared order, note count unchanged; fewer than 3 sections inapplicable)
- [X] T008 [US3] Generate tests/r6/metamorphic/export/verdicts.json with --write, review, run core.r6_mt_export

## Phase 6: Polish

- [X] T009 Determinism: run each check twice with --write to a scratch copy and compare bytes (SC-004); confirm every fails verdict carries a counterexample (SC-002) and the planted mismatch is refused in all three (SC-003)
- [X] T010 Run the three ctests and the MG-707/711 metamorphic tests (core.r6_metamorphic_*, core.r6_property_*)

## Dependencies

T001, T002 before the stories; T003 -> T004, T005 -> T006, T007 -> T008; stories independent of each other (disjoint
files) after T002. MVP: Phases 1-3.

## Analyze (2026-12-06)

- 7/7 FR and 4/4 SC covered (FR-001 T003, FR-002 T005, FR-003 T007, FR-004 T002/T004/T006/T008, FR-005 T002, FR-006
  T009, FR-007 T001-T008; SC-001..004 T004/T006/T008/T009). 0 critical, 0 high.
- Medium (fixed): spec US3-AS4 said "at least two sections" while T007 needs three (with section 0 fixed, two sections
  only rotate to the identity); the spec now says three and names the inapplicable case.

## Phase 7: Convergence

- [X] T011 Make the mgl_compile x enharmonic_respell counterexample name the expected and actual values (both SMF sizes and the first differing byte offset) in tests/r6/metamorphic/export/export_check.cpp per FR-005 (partial)
