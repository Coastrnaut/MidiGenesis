# Tasks: MG-2302 Mock phrase result marked "not model validation" (extends MG-071)

**Input**: design documents in `specs/2302-mg-2302-extends-mg-071-midi-llm-adapter-privacy-provider-consent-or/`
**Tests**: requested (FR-005, CTest `backlog.r8_029.ac01`).

## Phase 1: Setup

- [X] T001 Read generatePhraseWithModel in src/ai/ai.cpp and its MG-066 unit checks in tests/unit/test_ai.cpp (engine and usedModel assertions stay unchanged)

## Phase 2: Foundational

- [X] T002 Add to `struct PhraseOutcome` in include/midigenesis/ai/ai.h: `std::string source;` ("mock" | "model" | "fallback"), `bool modelValidation = false;` (true iff source == "model"), `std::string validationNote;` (mock: "mock result: not model validation"; fallback: "fallback: not model validation"; model: "")

## Phase 3: User Story 1 (P1) MVP

**Independent test**: `backlog.r8_029.ac01` prints `mg2302_mock_phrase_record_check: OK` and the planted fault `caught`.

- [X] T003 [US1] Write tests/ai/privacy/mg2302_mock_phrase_record_check.cpp first: oracle `recordOk(outcome, expectedSource)`; runs on a composed song (preset synthwave, seed 3) with MockProvider writing one valid note, a scripted non-mock provider (isMock false, name "scripted-model") writing the same reply, a mock with unusable replies, and a non-mock with unusable replies; checks source, modelValidation, validationNote, unchanged engine ("mock", "llm:<model>", fallback id) and identical applied notes for the mock and non-mock runs; planted fault: a mock outcome with source "mock" and no note (MG-071 state) and one with modelValidation true must be rejected
- [X] T004 [US1] Register `backlog.r8_029.ac01` (program `mg2302_mock_phrase_record_check` on mg_core_tests, PASS_REGULAR_EXPRESSION `mg2302_mock_phrase_record_check: OK`) in tests/privacy_provider_r7.cmake and add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv in sorted order
- [X] T005 [US1] Set the three fields in src/ai/ai.cpp generatePhraseWithModel at the model-success return and the fallback return; nothing else changes
- [X] T006 [US1] Build mg_core_tests through the build token; run `backlog.r8_029.ac01` and the MG-066 unit test through the test token

## Phase 4: Polish

- [X] T007 Remove RESUME.md in the last commit of MG-2302

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007.
