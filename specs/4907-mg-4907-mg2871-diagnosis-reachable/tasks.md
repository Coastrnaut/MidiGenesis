# Tasks: A person can run the diagnosis of cut-off replies (MG-4907)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/replies.md

**Tests**: asked for by FR-010. Test regex: see quickstart.md.

## Phase 1: Shared unit

- [x] T001 `include/midigenesis/orchestration/reply_records.h`: `addReplyFacts`, `diagnoseLine`, `repliesOfLog`, `readRunReplies`, `repliesJson`, `repliesText` (FR-001 to FR-004)
- [x] T002 `src/orchestration/reply_records.cpp`: facts of an answer; "`notes_parsed` (int, absent = the form has no note entries)"; "`status`, `recoverable_notes` and `recovered_notes` may be `unknown`"; stop reasons of local servers; HTTP status rule (plan, Design 1 and 2)

## Phase 2: User Story 1 - See what each reply of a run delivered (P1)

**Goal**: one command, a line per reply and the counts. **Independent test**: `backlog.mg4907.ac01`, `cli.mg4907_replies`.

- [x] T003 [US1] Tests `tests/core_standalone/reply_records_check.cpp`: planted research folder (partial with 3 notes, reasoning only, refusal, HTTP 500, context window, never sent, without an end, failed plan) and factory folder (whole, cut off, not sent yet); planted fault: the cut-off reply reported as delivered; the folders' bytes unchanged (FR-009, FR-010, SC-004)
- [x] T004 [US1] Folder readers in `src/orchestration/reply_records.cpp`: `wire.jsonl` with `result.json`, `run.json` with its attempts (FR-002, FR-003)
- [x] T005 [US1] `src/cli/replies_cli.cpp` and the row, usage line and call in `src/cli/main.cpp` (FR-001, FR-009)
- [x] T006 [US1] `tests/cli/replies.cmake` with the real binary: text, `--json`, two folders, a plain folder (exit 3), a wrong option (exit 2); register in `tests/cli/CMakeLists.txt`; the program of T003 is registered in `tests/privacy_provider_r7.cmake`

## Phase 3: User Story 2 - Older records still open (P1)

**Goal**: old logs read with `unknown` where they are silent. **Independent test**: the `old` part of `backlog.mg4907.ac01`.

- [x] T007 [US2] Cases in `tests/core_standalone/reply_records_check.cpp`: a cut-off answer without its length, an old refusal and error, a half-written last line, a repeated line; no missing figure shown as a number (FR-004, FR-006)

## Phase 4: User Story 3 - Runs keep the diagnosis themselves (P2)

**Goal**: the log line and the result file carry it. **Independent test**: `backlog.mg4907.ac02`.

- [x] T008 [US3] `tests/tools/real_validation.cpp`: both places that write an answer's log line add the facts after the spend file's line is made (FR-005, FR-007)
- [x] T009 [US3] `tests/tools/real_validation.cpp`: `reply_diagnosis` in the result file of `aisong`, `fullsong`, `bench` and `resume`, from the whole log (FR-005)
- [x] T010 [US3] Case `replyDiagnosisInTheRecords` in `tests/qt/test_real_validation_role_outcomes.cpp` with the stand-in answers `role_cut`, `role_cut_empty` and `role_context`: the line, the result file and the folder reader; the spend file has no new key; no reply text in the diagnosis (FR-005 to FR-008, FR-010, SC-005)

## Phase 5: Finish

- [x] T011 [P] `docs/cli/README.md`: the command, with what `unknown` means
- [x] T012 (decision 497) [P] The command's new words in closeout/night-new-texts.md; the owner's yes
- [x] T013 Build, run the regex of quickstart.md and name the log here (the runs t40 and t42 of 2026-12-31, closeout/reads-night-2.md section 35: green, before T018)
  Note for the reader (2027-01-01): after T018 and T019 all 17 tests of the regex Passed in gate 42 (MG-1807, run 20270101T234137Z at
  994a631da9, test-product.log sha256 7aaedf8b70): backlog.mg4907.ac01 and ac02 (no. 6949, 1894), cli.mg4907_replies (4930),
  backlog.mg2871.ac01 to ac03 (6946 to 6948) and the eleven test_real_validation_* (1738 to 1748).
- [x] T014 Generated lists in a last commit of their own (cmake/regen_generated.cmake)

## Dependencies

T001 and T002 come first. User Stories 1 and 2 share the folder reader (T004). User Story 3 needs T002 and T004. T011 and T012 can go side by side.

## Strategy

User Story 1 alone already serves a person; 2 and 3 follow in the same part. Tests are written with the code because builds are paused; the
red runs follow when a build is possible.

## Phase 6: Convergence

- [x] T015 Check `reply_diagnosis` in the result files of `fullsong` and `bench` in the stand-in tests that already run these commands; `resume` takes no stand-in, so read its code per FR-005 (partial)
- [x] T016 Cases in `tests/core_standalone/reply_records_check.cpp`: one request answered twice in a resumed run, and a whole answer that the run's result refused per US3/AC2 (partial)
- [x] T017 Cases in `tests/core_standalone/reply_records_check.cpp`: a log without a reply, a role name with control characters and too many letters, the stop names of local servers per Edge Cases (partial)
- [x] T018 A request whose arrival is uncertain counts as one without a known end and is no error reply (`uncertainEnd` in `src/orchestration/reply_records.cpp`; case `uncertain` in `tests/core_standalone/reply_records_check.cpp`) per FR-003 and ruling 589; not compiled, not run
- [x] T019 Each request without a known end is named in the text and in `without_known_end_requests[]`; the two batch codes are read as in `possiblyProcessed` (`src/orchestration/reply_records.cpp`; cases `research`, `uncertain`, `factory` and, on records that the factory writes itself, `factoryEnds` in `tests/core_standalone/reply_records_check.cpp`) per FR-003
