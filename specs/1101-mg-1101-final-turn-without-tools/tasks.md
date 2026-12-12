# Tasks: Final turn without tools at the tool-loop limit

**Input**: specs/1101-mg-1101-final-turn-without-tools/ (spec, plan, research, data-model, contracts/toolloop.md, quickstart)
**Tests**: requested (SC-001..005, FR-011); mock providers, counting spy and in-memory journal only.

## Phase 1: Setup

- [x] T001 Record the option-off baseline: run `core.role_tool_use`, the tool-safety limit tests and the e34/e36 recorded-fixture tests on the branch before changes and note pass in specs/1101-mg-1101-final-turn-without-tools/quickstart.md (SC-005 baseline)

## Phase 2: Foundational

- [x] T002 Add `finalTurnWithoutTools = false` to `ToolLoopOptions`, and `limitReached`, `FinalTurn finalTurn` (None | Answered | Invalid | Refused | NotSent) and `finalTurnReason` ("" | tool_call | truncated | malformed | refusal | <provider failure code>) to `ToolLoopResult`; add `tool.final_turn_invalid` to the codes comment, in include/midigenesis/ai/toolloop.h (FR-001, data-model)
- [x] T003 Extract the existing one-call block (savedResponse / beforeSend / send / afterResponse) into a local helper used by the loop body, with no behaviour change, in src/ai/toolloop.cpp (FR-010)

## Phase 3: User Story 1 - One last answer (P1)

- [x] T004 [US1] Tests first in tests/core_standalone/final_turn_check.cpp (registered as `core.final_turn` in tests/core/CMakeLists.txt, mg_core_tests, links mg_ai): always-tool script limit 4 -> 5 sends, the 5th with 0 tools and the same model/system/schema/maxTokens, text reply accepted with limitReached and finalTurn Answered; early answer -> no final turn; limit 1 edge (SC-001)
- [x] T005 [US1] At the limit, when the option is set, build the final request (`tools` cleared, nothing added, same provider) and send it once through the helper with iteration limit+1, in src/ai/toolloop.cpp (FR-002, FR-003, FR-004, FR-006)

## Phase 4: User Story 2 - Invalid final reply (P1)

- [x] T006 [US2] Tests in tests/core_standalone/final_turn_check.cpp: final reply as tool call, max tokens, schema-invalid text, refusal and provider failure -> `tool.final_turn_invalid` with reason (or the provider code), no tool run, exactly N+1 sends (SC-002)
- [x] T007 [US2] Classify the final reply and return without any further send, in src/ai/toolloop.cpp (FR-005)

## Phase 5: User Story 3 - Reserve before the final send (P1)

- [x] T008 [US3] Test in tests/core_standalone/final_turn_check.cpp: an in-memory journal whose beforeSend refuses iteration N+1 with a budget code (reserve shortfall stub) -> N sends, finalTurn Refused, failure = that code; a journal that accepts records the dispatch before the send (order check) (SC-003, R8F39-AC02)
- [x] T009 [US3] Map a journal refusal at iteration N+1 to finalTurn Refused in src/ai/toolloop.cpp (FR-007)

## Phase 6: User Story 4 - Crash never resends (P1)

- [x] T010 [US4] Test in tests/core_standalone/final_turn_check.cpp: journal holds dispatch N+1 without an answer -> resume sends 0 and stops with the journal's uncertain code; journal holds answer N+1 -> replayed, 0 sends (SC-004, R8F39-AC03; FR-008)

## Phase 7: User Story 5 - Probe sequence (P2)

- [x] T011 [US5] Turn the option on for `never_ends` and `repeat_call` and update their replies and expected counts (limit + 1 calls); add script `final_turn_tool_call` for the invalid path, in src/mcp/studio/studio_toolsafety_limits.cpp (FR-009)
- [x] T012 [P] [US5] Map `tool.final_turn_invalid` to "budget" in src/cli/studio_toolsafety_inject.cpp (FR-009)
- [x] T013 [US5] Update the limit-check expectations in tests/cli/studio/toolsafety/toolsafety_limits_check.cpp (FR-009)
- [x] T014 [P] [US5] Set `opts.finalTurnWithoutTools = true` and report the final turn in the role events in src/mcp/studio/studio_roles.cpp (Assumptions)

## Phase 8: Polish

- [x] T015 Build through the token; run `core.final_turn`, `core.role_tool_use`, tool-safety tests, e34/e36 tests and `^(governance|docs)\.`; confirm option-off results equal T001 (SC-005); record in quickstart.md

## Dependencies

T002-T003 before all stories. US1 before US2-US4 (same code path). US5 after US1-US2. T012 and T014 are independent [P].

## Implementation strategy

MVP: US1 + US2 (one bounded final turn). Then US3/US4 (journal paths, mostly tests), then US5.

Implement pass (2026-12-10, speckit-implement): T001-T015 verified against the code (toolloop option, one-call helper, final-turn classification, journal refusal and resume, toolsafety scripts and mapping, studio roles event) and ticked; results in quickstart.md.

## Follow-up from the converge audit (2026-12-12)

- [X] T016 Show that unfinished work can be inspected after a refusal: `unfinishedWorkAfterRefusal` in `tests/cli/studio/roles/roles_check.cpp` (`core.r6_studio_role_run`: the staged proposal is listed, opens and holds its note) and `expectFinishedWork` in `tests/core_standalone/final_turn_check.cpp` (`core.final_turn`: finished tool turns stay readable) (acceptance CX002-0031) - written, not run: run deferred to the final test run
