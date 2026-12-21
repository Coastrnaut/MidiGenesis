# Tasks: Critique check shows its source facts, cited results and error rates

**Input**: spec.md, plan.md, data-model.md, contracts/critique-sources.md

## Phase 1: Foundation

- [x] T001 Add the core unit in include/midigenesis/orchestration/critique_evidence.h and src/orchestration/critique_evidence.cpp and register it in src/CMakeLists.txt

## Phase 2: User Story 1, the fact behind a label (P1)

Independent test: planted facts, one critique, source lines read back.

- [x] T002 [US1] Source entries with fact, metric, value, section, first and last bar and one sentence; "whole song" without bars (FR-001) in src/orchestration/critique_evidence.cpp
- [x] T003 [US1] Option `--sources` in src/cli/studio/studio_critique_check.cpp and input `sources` in src/mcp/tools/critique_check_tools.cpp; no option, no changed byte (FR-003, FR-004)
- [x] T004 [US1] Source line first in the details box: src/orchestration/agent_findings.cpp and src/gui/agent_findings_panel.cpp (FR-005)

## Phase 3: User Story 2, cited results (P2)

Independent test: three statements, one recorded, one unknown, one without an id.

- [x] T005 [US2] Cited, uncited and unknown counts; ids "1 to 128 characters from letters, digits, `_`, `-`, `.`, `:`; at most 4096 ids; no duplicates" in src/orchestration/critique_evidence.cpp (FR-002)
- [x] T006 [US2] Option `--tool-results FILE` and input `tool_results` in the same two front ends (FR-002, FR-004)

## Phase 4: User Story 3, error rates (P2)

Independent test: a planted set with one error of each kind, then the 600 statement set.

- [x] T007 [US3] False accept, false reject and abstain with count, total, rate or not available, and ids, in src/orchestration/critique_evidence.cpp (FR-006, FR-007)
- [x] T008 [US3] Command `studio critique rates` in src/cli/studio/studio_critique_check.cpp (FR-006, FR-010)

## Phase 5: User Story 4, a reverb claim (P3)

Independent test: planted production claims.

- [x] T009 [US4] Note `outside_the_score` on production claims without a fact, labels unchanged (FR-008) in src/orchestration/critique_evidence.cpp

## Phase 6: Tests, docs and checks

- [x] T010 Tests core.critique_evidence and core.critique_rates (tests/r6/critique/check/critique_evidence_check.cpp), cli.studio_critique_sources (critique_sources.cmake), mcp.critique_sources, and a new case in tests/gui/test_agent_findings_panel.cpp
- [x] T011 Read-only proof for AI roles: the tool is read-only and no role tool offers the rates or the labelled set (FR-009) in the mcp.critique_sources test
- [x] T012 docs/cli/README.md, the generated command and tool references and the interface index
- [x] T013 Plant each fault of SC-004, see its test fail, restore, and record it in quickstart.md

## Dependencies

T001 before all; T002 to T009 before T010; T012 and T013 last. T004 and T007 can run in parallel with T003.

## Implementation Strategy

User Story 1 alone is a useful first step; the others add to the same unit.
