# Tasks: A credential in a tool result is hidden like one in a tool call (MG-4297)

**Input**: Design documents from `specs/4297-mg-4297-tool-results-get-the-same-credential-rule/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/credential-fields.md

**Tests**: written first. The window test opens a song into which a credential was pasted, and works with the Composer's roles as a person does.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

- [ ] T001 Reproduce on the version before this change, seen red: a comment with `accessToken`, one with a number under `password`, one with `password` inside a text; each reaches the scripted provider, tests/gui/test_mg4297_tool_answer_credential.cpp
- [ ] T002 Register the named tests `backlog.mg_4297.*`, tests/gui/CMakeLists.txt, tests/core_standalone/CMakeLists.txt

## Phase 2: Foundational

- [ ] T003 Test of every row of contracts/credential-fields.md, the second run, the count and valid JSON (FR-001, FR-002, FR-004), tests/core_standalone/secret_scan_check.cpp
- [ ] T004 One list of names for both rules: "Compared without case, `_` and `-`", include/midigenesis/ai/secret_scan.h, src/ai/secret_scan.cpp, src/ai/consent/privacy.cpp
- [ ] T005 The added forms in the second stage; `core.redaction_parity` stays green without a change to its expected first stage, src/ai/secret_scan.cpp

## Phase 3: User Story 1 - A pasted password does not go to the AI (P1)

**Goal**: the provider gets the music without the credential.

**Independent Test**: the 24 planted values against what the scripted provider received.

- [ ] T006 [US1] Test `pasted_in_a_comment`: the song of T001, a role with tools, both providers' request forms; also the second request that carries the AI's answer (FR-001, SC-001), tests/gui/test_mg4297_tool_answer_credential.cpp
- [ ] T007 [US1] Test `sent_without_credential`: 8 forms in a tool answer, an AI answer and a message; the count in the window includes them (FR-005, FR-007, SC-001), tests/core_standalone/r6_tool_result_redaction_check.cpp

## Phase 4: User Story 2 - It is not kept either (P1)

**Goal**: nothing to find later.

**Independent Test**: the opened transcript and all files.

- [ ] T008 [US2] Test `kept_without_credential`: Tools > Transcripts, the song's files, the data folder, an audit file with text; a task interrupted after the tool goes on after a restart without asking the tool again; the remark for a changed answer is set (FR-003, FR-007, SC-002), tests/gui/test_mg4297_tool_answer_credential.cpp
- [ ] T009 [US2] Test `older_records`: a transcript and a task record written without the rule can be opened and continued; their bytes stay; the request that follows is hidden (FR-008, SC-004), tests/gui/test_mg4297_tool_answer_credential.cpp
- [ ] T010 [US2] The record of a running task hides the fields before writing and in the comparison with a repeated tool, src/workspace/durable_tool_loop.cpp

## Phase 5: User Story 3 - The music stays whole (P1)

**Goal**: no damaged song.

**Independent Test**: all musical tools, before and after.

- [ ] T011 [US3] Test `music_unchanged`: each musical tool's answer for the songs of the tests passes the filter with the same bytes as with the search of before; `token` stays; "The secret chord" and a section "Password" stay (FR-006, SC-003), tests/core_standalone/r6_tool_result_redaction_check.cpp

## Phase 6: Polish

- [ ] T012 [P] A sentence in both guides: what is hidden in tool answers, and that unusual forms can be missed (FR-009), docs/guides/privacy-security.md, docs/guides/ai-composer.md
- [ ] T013 The four planted faults of quickstart.md: each turns exactly its test red, quickstart.md
- [ ] T014 The tests of the changed areas pass with current programs; made-up values only, no provider contacted (FR-010), tests/gui/test_mg4297_tool_answer_credential.cpp

## Dependencies & Execution Order

T001 to T005; then T006, T007 and T011; T008 and T009 before T010; then T012 to T014.

## Parallel Example

T012 beside T011.

## Implementation Strategy

T003 to T005 already bring story 1 and most of story 2. T010 is the only other place.
