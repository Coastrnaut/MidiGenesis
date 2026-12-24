# Tasks: The studio window shows the reasoning-setting verdict of the audit

**Input**: Design documents from `specs/3943-mg-3943-studio-verdict-display/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/verdict-line.md, quickstart.md
**Tests**: requested (offscreen QtTest, ledger AC-3).

## Phase 1: Setup

- [X] T001 Create the helper declarations `QString reasoningVerdictLine(const mg::ai::AuditRecord&)` and `QString noCallYetLine()` in namespace mg::gui in src/gui/reasoning_verdict_text.h (includes midigenesis/ai/audit.h and QString only)

## Phase 2: Foundational

- [X] T002 Implement src/gui/reasoning_verdict_text.cpp: word = `r.effortAccepted`, "" -> "not audited"; the setting phrase is "Thinking was off" for `effortSent == "off"`, otherwise "Reasoning was <effortSent>"; reasons exactly per the data-model.md table (no setting; honoured or ignored with and without a breakdown; unknown without a breakdown; unknown with a reported count, "which does not show whether the setting was followed"); the line is "Reasoning setting: <word>. <reasons>"; no other field of the record is read (FR-002, FR-003, FR-004, FR-007, FR-009)

## Phase 3: User Story 1 - See whether the local model followed the reasoning setting (P1)

**Goal**: the verdict line appears under "Last status check" for the last call.
**Independent test**: planted records give the four US1 wordings; a loopback check sets the line from its own record.

- [X] T003 [P] [US1] Write tests/gui/test_reasoning_verdict_line.cpp slot `wordingsMatchTheScenarios`: records for off/0 honoured, off/812 ignored, high/512 honoured, medium/not reported unknown and off/not reported unknown give exactly the spec's texts; and slot `checkSetsTheLine` (MainWindow offscreen, LocalCompatible on a loopback MockHttpServer from tests/support, session consent prompter, fake model): before `checkStatus()` the label `providerReasoningVerdict` shows `noCallYetLine()`, afterwards it equals `reasoningVerdictLine` of that call's record ("This call handed no reasoning setting to a local server.") (SC-002, SC-003)
- [X] T004 [US1] In src/gui/provider_studio.h add `QLabel* reasoningVerdict_` and `QString reasoningVerdictText() const`; in src/gui/provider_studio.cpp create the label `providerReasoningVerdict` (accessible description "Reasoning setting verdict", its text is the spoken name, word wrap, text `noCallYetLine()`) directly after `studioLastCheck` in the same layout (FR-001, FR-005, FR-006)
- [X] T005 [US1] In src/gui/provider_studio.cpp `checkStatus()`, after `chain.send(req)` returns (success or failure), set the label from `chain.audit().records.back()` when the records are not empty; a call refused before the chain is built leaves the line as it was; no request is made for the line (FR-001, FR-006, FR-008, Edge Cases)

## Phase 4: User Story 2 - No verdict is never shown as a pass (P1)

**Independent test**: an empty-verdict record and a fresh window both read "not audited".

- [X] T006 [US2] Add slot `noVerdictIsNotAudited` to tests/gui/test_reasoning_verdict_line.cpp: a record with `effortSent` "" (any usage) reads "Reasoning setting: not audited. This call handed no reasoning setting to a local server."; `noCallYetLine()` equals the FR-005 text; neither contains "honoured" (US2, SC-001)

## Phase 5: User Story 3 - The words follow the core verdict exactly (P2)

**Independent test**: all 15 combinations.

- [X] T007 [US3] Add slot `fifteenCombinationsFollowTheCore` to tests/gui/test_reasoning_verdict_line.cpp: for setting in {"", off, low, medium, high} x report in {not reported, 0, 300}, build the record with `effortAccepted = mg::ai::reasoningVerdict(setting, usage)`; the word after "Reasoning setting: " equals the verdict ("not audited" for ""), an unknown or empty verdict never yields "honoured", and the line contains no prompt text planted in the record's other fields (SC-001, FR-007)
- [X] T008 [US3] Add slot `verdictWithoutBreakdown` to tests/gui/test_reasoning_verdict_line.cpp: a record with verdict honoured and `reasoningReported` false reads "...; the record does not say what the local server reported." (FR-009)

## Phase 6: Polish

- [X] T009 Re-read spec FR-001..FR-009 against src/gui/reasoning_verdict_text.cpp and src/gui/provider_studio.cpp; keep the wording of the data-model table and the code identical
- [X] T010 Combined build of MG-3940..3946 (fresh configure for the new sources, build token, `-j 5`, targets per quickstart.md) and offscreen run of `test_reasoning_verdict_line` and `test_payload_inspector_dialog` through the test token with `--timeout 900` (SC-004) (2026-12-24, slot-2b at e184ec5595, fresh configure: both passed, C:/GIT/MidiGenesis-tmp/group-logs/g3/test-green-1.log; planted-3943-no-verdict-2026-12-24 (the older plant did not compile) turns checkSetsTheLine red, spec-handover/3943-plants-run-2026-12-24/test-plantA.log)

## Dependencies

T001 -> T002 -> (T003, T006, T007, T008 tests; T004 -> T005) -> T009 -> T010. US2 and US3 need only T002; US1 also needs T004-T005.

## Parallel examples

T003 can be written beside T004 (different files). T006-T008 are in one file and go in order.

## Implementation strategy

MVP is US1 (T001-T005); US2 and US3 add tests only. Build and test are left for T010, the combined build (lead ruling).
