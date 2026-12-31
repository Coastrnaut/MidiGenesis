# Tasks: MG-2871 Truncation diagnosis and delivery outcomes per role

**Input**: spec.md, plan.md, data-model.md, contracts/truncation-diagnosis.md, quickstart.md
**Tests**: requested (FR-009: backlog.mg2871.ac01..ac03)

## Phase 1: Setup

- [x] T001 Declare ReplyFacts, RoleDiagnosis, BriefOutcome, FallbackRecord and StageFacts with the contract's functions in include/midigenesis/orchestration/truncation_diagnosis.h (status `delivered` | `delivered_partial` | `no_answer` | `no_viable_candidate`; cause `none` | `output_limit` | `reasoning_exhausted` | `invalid_music`; T013 adds three)

## Phase 2: Foundational

- [x] T002 Create src/orchestration/truncation_diagnosis.cpp with the code-name helpers and roleDiagnosisToJson (recoverable_notes "yes"/"no")

## Phase 3: User Story 1 - one diagnosis per role reply (P1)

- [x] T003 [US1] Implement diagnoseReply in src/orchestration/truncation_diagnosis.cpp per the data-model rules (candidateCount 0 → no_viable_candidate; cut off and empty → no_answer, 0 notes; cut off with text → delivered_partial; reasoning*10 >= output*9 with empty answer → reasoning_exhausted; complete with musicValid false → invalid_music; material `none` unless cut off)
- [x] T004 [US1] Write mode `reply` of tests/core_standalone/mg2871_truncation_diagnosis_check.cpp with the US1 scenarios and the planted diagnoses (truncated reported delivered, empty answer with notes, reasoning exhaustion reported as invalid music)

## Phase 4: User Story 2 - batch report and lineages (P1)

- [x] T005 [US2] Implement batchReport and countLineages in src/orchestration/truncation_diagnosis.cpp (no route-ok plan → `no_candidate`, no role entries; totals per status)
- [x] T006 [US2] Write mode `batch` (planted 7 of 30; 5 replies over 3 lineages; planted role reasons for unreached briefs and a lineage counted twice)

## Phase 5: User Story 3 - fallback record and stage lines (P2)

- [x] T007 [US3] Implement fallbackRecordToJson, stageLines and reasoningShareLine in src/orchestration/truncation_diagnosis.cpp (fixed stage order; only stages that happened; `unknown` and `not reported` wording)
- [x] T008 [US3] Write mode `stages` (notes vs commentary_only, five lines in order, share 3900 of 4096 → 95%; planted commentary reported as notes and stages merged into one line)

## Phase 6: Polish

- [x] T009 Register the program and backlog.mg2871.ac01..ac03 in tests/privacy_provider_r7.cmake and add their rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [x] T010 Reconfigure, build mg_core_tests, run the quickstart regex and tick the tasks

## Phase 7: Research's sentences of 2026-12-25

- [x] T011 [US1] Red cases in tests/core_standalone/mg2871_truncation_diagnosis_check.cpp: ended normally with 0 characters (with and without a tool call, and with candidate count 0), refusal, context window, provider error; planted: 0 characters reported as delivered, a refusal as an answer, an error without its cause
- [x] T012 [US2] Pass the wrong lineage counter through the same check function as the right one, in the same file
- [x] T013 [US1] `toolCall`, `ContextExhausted`, `Refusal` and `ProviderError` in include/midigenesis/orchestration/truncation_diagnosis.h and src/orchestration/truncation_diagnosis.cpp
- [x] T014 Run `ctest --preset agent-ninja-release -R "backlog\.mg2871" -j 8` and name the log here (test log closeout/group-1-logs/t12-named-tests.log, 2026-12-31: 3 of 3 green)

## Dependencies

T001 → T002 → US1 → US2 (uses diagnoseReply) → US3 → T009 → T010. One source and one test file, so the stories run in order.

## Implementation strategy

MVP is US1; US2 and US3 build on it. The six splits in plan.md stay out of this id.
