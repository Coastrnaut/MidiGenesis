# Tasks: MG-211 Orchestrator role

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/orchestrator-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/orchestration/orchestrator.h per contracts/orchestrator-api.md: `OrcLayer` (Foreground | Harmony | Bass | Rhythm), `orchestraLayer`, `orchestraLayerName`, `OrcAssignment` (source "plan | program | role_default | rhythm"), `resolveInstrument`, `OrcSection`, `OrcFinding` (codes orc.range, orc.polyphony, orc.articulation, orc.crowded_foreground, orc.no_foreground, orc.masking, orc.doubling), `OrcOptions` (maxFindings 500), `OrcReview`, `OrcRequest` (candidates "1..8", allowDoubling false), `OrcCandidate`, `OrcResult`, `analyseOrchestration`, `proposeOrchestration`, `orchestrationProposal`, `orchestrationReviewToJson` (FR-001..FR-007)

## Phase 2: User Story 1 - Orchestration review (P1)

- [X] T002 [US1] Write failing tests in tests/unit/test_orch_orchestrator.cpp: `roleProfile`, `layersAndResolution` (role -> layer; plan instrument with matching program -> source plan; program within role -> program; otherwise role_default; drums -> rhythm), `instrumentFindings` (violin note 50 -> orc.range in its bar; three simultaneous synth_lead notes -> orc.polyphony; staccato pad -> orc.articulation), `balanceFindings` (three active lead tracks -> orc.crowded_foreground; pad median within 3 of lead -> orc.masking; octave doubling -> orc.doubling info; pad and bass only -> orc.no_foreground info; balance counts per section), `balancedArrangement` (no warnings), `noTracks` (orch.orc.no_tracks) (FR-001, FR-002, SC-003)

## Phase 3: User Story 2 - Recolour and re-texture (P1)

- [X] T003 [US2] Write failing tests in tests/unit/test_orch_orchestrator.cpp: `candidatesRespectInstrument` (oracle with literal strings range 28..103, polyphony 8: zero out of range, polyphony <= 8, no masking with LEAD; foreground count unchanged), `recolourViolin` (instrument violin -> adjust_track program 40; every note 55..103, polyphony <= 2 by oracle), `doublingRequested` (allowDoubling admits candidates the default drops for doubling only; default never doubles the foreground), `metricsReported`, `deterministicDistinct`, `badRequests` (unknown track/section/instrument/strategy, drum track, trumpet for strings, 0 and 9 candidates, non-orchestration strategy) (FR-003, FR-004, SC-001, SC-002)

## Phase 4: User Story 3 - Locks and proposals (P2)

- [X] T004 [US3] Write failing tests `lockedNotesSurvive`, `lockedRefused` (track and section -> orch.orc.locked), `proposalThroughState` (author orchestrator; nothing before approval; approved section equals the candidate) in tests/unit/test_orch_orchestrator.cpp (FR-005, FR-006, SC-004)

## Phase 5: User Story 4 - Commentary (P3)

- [X] T005 [US4] Write failing test `providerCommentary` (mock labelled; bad answer falls back; offline JSON stable) in tests/unit/test_orch_orchestrator.cpp (FR-007)
- [X] T006 Add an orchestrator step to tests/core_standalone/orchestration_check.cpp (layer mapping; review; a candidate stages)
- [X] T007 Record the failing build to .autonomy/evidence/MG-211/red-phase-build.log
- [X] T008 Implement src/orchestration/orchestrator.cpp per spec Clarifications (resolution, layers, instrument findings via theory::checkInstrument rules, section review, proposals, metrics through analysis::computeExtendedMetrics) and add the `orchestrator` profile to src/orchestration/role.cpp

## Phase 6: Polish

- [X] T009 [P] Write docs/orchestration/orchestrator.md (layers, resolution, findings, candidates, sources S060/S002, instrument table limitation) and add the MG-211 note to docs/research/round2-musical-intelligence.md
- [X] T010 Run the native checks (Debug and Release builds, Release ctest orch subset, core-only build and tests) and save .autonomy/evidence/MG-211/feature-check.log (SC-004)
- [X] T011 Commit `feat(mg-211): ...` without attribution trailers

## Dependencies

T001 -> T002..T006 -> T007 red build -> T008 -> T009..T011.

## Parallel opportunities

T009 alongside T010 preparation.

## Implementation strategy

MVP = US1 + US2 (constraints and balance review, constrained recolouring); then locks/proposals and commentary.
