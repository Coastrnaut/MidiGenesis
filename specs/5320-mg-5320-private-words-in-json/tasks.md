# Tasks: Private words stay out of what is sent, also inside JSON (MG-5320)

**Input**: `specs/5320-mg-5320-private-words-in-json/` (spec.md, plan.md, research.md, data-model.md, contracts/masking.md, quickstart.md)

**Tests**: asked for, written first. Stand-ins only.

**Hold**: no task from T003 on begins before an outside reader has read the spec (lead, 2026-12-29).

## Phase 1: Setup

- [ ] T001 (2026-12-30: the ledger entry of 2026-12-29 names this folder in spec_path) The lead allocates MG-5320 in the ledger and binds it to this folder
- [x] T002 An outside reader reads spec.md, plan.md and both checklists and writes a report; what it finds is mended in specs/5320-mg-5320-private-words-in-json/

## Phase 2: Foundational

- [x] T003 Add `escapeEndsAt`, `replacementStart` and `beforeEscapedQuote` to include/midigenesis/ai/secret_scan.h and src/ai/secret_scan.cpp (plan, Design 1)
- [x] T004 Before the build: run the old and the new masking over the texts behind the expected values in tests/ (small program outside the repository) and name each value that would move to the lead, also those that an e-mail address or a `/` after a backslash moves; write the list into research.md R5 (FR-006)

## Phase 3: User Story 1 - My name stays here, also at the start of a line (P1)

**Goal**: FR-001, FR-002, FR-003, FR-011. **Independent test**: `core.mg5320_json_text`, and the recorded bytes of the AI action window.

- [x] T005 [US1] Test first: tests/ai/privacy/mg5320_json_text_check.cpp, registered in tests/core/CMakeLists.txt as `core.mg5320_json_text`: the 20 kinds of the measurement and `Bearer`, `api_key =` and `"password" :` with a break inside, in the 15 surroundings, in plain text, in JSON and in JSON inside JSON (nothing goes out, both levels can be read, what stands beside the value is there, apart from the edge cases named in FR-003); a line break and then `\\nas01\"` (the server's name is gone); the rows of contracts/masking.md; masking all these results again changes nothing (SC-007); a text without a finding keeps its bytes (FR-006); a real Windows path at the start, after `\n` and before `\"`; a user name and a track name that begin with the letter of an escape; a row each for `file://` and `Bearer` after a backslash, and `\u000A` like `\u000a`
- [x] T006 [US1] Test first: a case in tests/gui/test_ai_connection_e2e.cpp (the AI connection behind the real chain with a recording stand-in): two lines with the user name at the start of the second, sent through the AI connection to a recording stand-in; the name is nowhere in the bytes (SC-004)
- [x] T007 [US1] Starts in src/ai/secret_scan.cpp: `boundaryPass` and `homeBoundary`, `emails` (plan, Design 2 and 4)
- [x] T008 [US1] Starts in src/ai/consent/privacy.cpp: `replaceTerm`, `replacePatterns`, `ownName`, `mglWord` (plan, Design 2 and 3)
- [x] T009 [US1] Ends in src/ai/secret_scan.cpp: `pathTail`, the `api_key=` value, `replaceLongRuns` (plan, Design 5)
- [x] T010 [US1] Quoted values in src/ai/secret_scan.cpp: `escapedCredentials`, `apiKeyFormAt`, and the blanks inside `bearer`, `apiKeyFormAt` and `jsonCredentials` (plan, Design 7)

## Phase 4: User Story 2 - The model gets whole answers (P2)

**Goal**: FR-004. **Independent test**: `core.mg4717_own_names` with the grammar answer.

- [x] T011 [US2] Test first: tests/ai/privacy/mg4717_own_names_check.cpp compares the answer of `mgl_grammar` as JSON again, for every role that may ask for it, and reports 0 damaged answers (SC-003); a real `\\server\share\song.mid` in JSON is masked, and so are the person's `tab\\there\"` and a part of the grammar's pattern
- [x] T012 [US2] `uncPaths` in src/ai/secret_scan.cpp and the closed list from the grammar in src/ai/consent/privacy.cpp (plan, Design 6)

## Phase 5: User Story 3 - The preview shows what is sent (P2)

**Goal**: FR-008. **Independent test**: the box against the recorded text.

- [x] T013 [US3] Test first: cases in tests/gui/test_revision_request_panel.cpp: the box shows `[personal]` and the stand-in name of a track; its text after the blank line, its size and its fingerprint equal those of the text that the masking step gives a stand-in provider; a request without private things shows its bytes unchanged; the saved fingerprint is the same as before
- [x] T014 [US3] `previewText` in src/gui/revision_request_panel.cpp (plan, Design 9)

## Phase 6: Polish

- [x] T015 [P] Texts with escapes in tests/core_standalone/redaction_parity_check.cpp; each new difference with its reason in tests/fixtures/privacy/mg1031-expected-differences.tsv (SC-006)
- [x] T016 [P] 400,000 bytes of backslashes, and of `\"`, in tests/core_standalone/redaction_long_input_check.cpp, within the time limit of the test
- [x] T017 Red run on the base commit, then the build and the tests of quickstart.md, the tests of the areas ai, privacy and GUI, the user-path test; logs named in the report
- [ ] T018 (2026-12-30, from the outside reader's report C:/GIT/MidiGenesis-tmp/closeout/converge-5320-code.md: every FR met but FR-005; "Look at the mend": C1 and C2 closed, yes for the code and its rows, if the gate shows the own tests green. It does: the six tests named below Passed in gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log) converge by an outside reader
- [x] T019 [US1] Test first, before T007: in tests/ai/privacy/mg5320_json_text_check.cpp an answer of a stand-in model, `{"note": "first\nlead 1 is softer"}`, goes through the privacy layer, gets the real name back and is sent again; the real name is nowhere in the recorded bytes, "lead 1" is (US1 scenario 7, SC-009)

**Sources of the ticks** (logs in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-5320/`): red at 32d3bb0cba, `red-test.log`: `core.mg5320_json_text`, `core.mg4717_own_names`, `test_ai_connection_e2e` and `test_revision_request_panel` fail (T005, T006, T011, T019). Green at a42ff688cf, `green2-test.log` and `green2-cases.log`, 6 of 6: `core.mg5320_json_text` (T003, T005, T007 to T010, T019), `core.mg4717_own_names` (T011, T012), `core.redaction_parity` (T015), `core.redaction_long_input` (T016), `test_ai_connection_e2e` (T006), `test_revision_request_panel` (T014). T004: `moved.txt`, run by the builder; told to the lead on 2026-12-29. T004 and T008 are open again since the outside reading of the code (`C:/GIT/MidiGenesis-tmp/closeout/converge-5320-code.md`, C1 and C2). Both ticked again on 2026-12-29: T004 from `moved2.txt` (on 31fcb60505, the same 157 texts; told to the lead), T008 from gate 15, run MG-1807 20261229T104250Z at c6a238703a, `core.mg5320_json_text` passed. T007, changed by the same mend: the same run. T013: `test_revision_request_panel`, red in `red-test.log`, passed in gate 15 with the case of ad91d49c52. T017: `red-test.log`, and gate 15 with every test of quickstart.md and the user-path test `test_ai_connection_e2e` passed (5,528 passed, 8 skipped, none failed).

## Dependencies

- T002 before everything from T003 on. T003 before T007 to T012. T005, T006, T011, T013 and T019 are written before their code. US3 needs no other story.
- T015 and T016 can run beside each other.

**Smallest useful step**: US1. All three stories join together, because they touch the same rules.
