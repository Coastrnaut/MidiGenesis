# Tasks: The privacy notice names who controls what the recipient keeps (MG-2355)

**Input**: Design documents from `specs/2355-mg-2355-extends-mg-178-local-qwen-lm-studio-privacy-provider-consent/`
**Tests**: requested by the spec (FR-006, CTest `backlog.r8_082.ac01`).

## Phase 1: Setup

- [X] T001 Move the MG-2300 registration from tests/gui/privacy_provider_r7.cmake to a group file tests/privacy_provider_r7.cmake (Qt-free checks first, Qt tests inside `if(MIDIGENESIS_BUILD_QT AND TARGET mg_gui)`), include it from tests/CMakeLists.txt in place of the gui include

## Phase 2: Foundational

- [X] T002 Add `std::string controlledBy;` to `RetentionDisclosure` in include/midigenesis/ai/privacy.h and fill it in `retentionDisclosure()` in src/ai/consent/privacy.cpp with the four fixed texts of contracts/retention-control.md (local, remote compatible, Claude, offline and mock); `claudeBatchRetention()` gets the Claude text

## Phase 3: User Story 1 - Local Qwen / LM Studio notice (P1)

- [X] T003 [US1] In `describeWhatIsSent()` (src/ai/consent/privacy_summary.cpp) add the statement id `retention_control`, text = `controlledBy`, sent = false, directly after `retention`; add the id to the statement-id comment in include/midigenesis/ai/privacy_summary.h
- [X] T004 [US1] Write tests/ai/privacy/mg2355_retention_role_check.cpp: an oracle `checkNotice(summary, expectedRole)` requiring one `recipient`, one `retention` and one `retention_control` statement, the role directly after retention, sent false and the exact text; for the local server at 127.0.0.1:1234 it must pass and the same oracle on that notice with `retention_control` removed (planted) must fail; prints "mg2355_retention_role_check: OK"
- [X] T005 [US1] Register `backlog.r8_082.ac01` (mg_core_tests, PASS_REGULAR_EXPRESSION "mg2355_retention_role_check: OK", TIMEOUT 300) in tests/privacy_provider_r7.cmake

## Phase 4: User Story 2 - Same rule for every recipient (P2)

- [X] T006 [US2] Extend the check to the approved remote server, Claude, offline and the mock provider with their fixed texts, and assert the text of every other statement equals the notice built without the role statement (FR-004)

## Phase 5: Polish

- [X] T007 Add `backlog.r8_082.ac01	same test, same sources, runs in test-release	yes` to tests/governance/gate_core_step/core-step-dropped-tests.tsv in sorted position
- [X] T008 Add one sentence to the "Where it is kept" part of docs/guides/privacy-security.md: the in-app "What is sent and to whom" notice names who controls what each recipient keeps
- [X] T009 Build mg_core_tests and run `^(backlog\.r8_082\.ac01|core\.privacy_summary|core\.lmstudio_prompt_log)$` plus the content-scope check; record results here. Result 2026-12-22: backlog.r8_082.ac01, core.privacy_summary, core.lmstudio_prompt_log and ai.content_scope pass (4/4); the planted notice without a role statement is caught every run; no golden or GUI test reads the summary text, so no golden changed

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007/T008 → T009.

## Implementation Strategy

MVP is US1 (T001-T005); US2 extends the same check.
