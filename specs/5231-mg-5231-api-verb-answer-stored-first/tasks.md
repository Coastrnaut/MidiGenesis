# Tasks: The answer of a Claude API request of the AI verbs is stored before it is used (MG-5231)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/answer-file.md, quickstart.md
**Tests**: requested (AC-2, AC-3; tests first, each red before its code). Plants are written as patches only, not run here.
Logs: C:/GIT/MidiGenesis-tmp/spec-handover/mg-5231/. A box is ticked only from its log (tick rule).

## Phase 1: Setup

- [x] T001 Merge MG-5240 (ca42fe2193) into the branch from origin/main 06b817af03 and configure the Ninja tree (configure log) (merge c1f967a2ef; spec-handover/mg-5231/configure.log, configure rc=0)

## Phase 2: Foundational (declarations the tests compile against)

- [x] T002 Declare in include/midigenesis/ai/api_verb_route.h: `SendOutcome::answerFile` (UTF-8 path, "" when not stored) and `answerStored`; `struct UnusedAnswer { std::string file, callId, text, problem; }`; `std::vector<UnusedAnswer> unusedAnswers(const std::filesystem::path& folder, const std::string& projectId)` (newest first, writes nothing); `bool markAnswerUsed(const std::string& file)` (renames `api-call-<n>[-k].txt` inside a `replies` folder to `<stem>.used.txt`, false otherwise); `void forgetAnswers(const std::filesystem::path& folder, const std::string& projectId)`; `Options::afterAnswerStoredForTest` (std::function<void()>, empty by default); empty stand-in bodies in src/ai/api_verb_route.cpp so the tests build and fail

## Phase 3: User Story 1 - stored before it is shown (P1)

**Independent test**: one send with the scripted stand-in; the folder read through the seam before the closing line.

- [x] T003 [P] [US1] Case `answer_stored_first` in tests/ai/budget/api_verb_route_check.cpp, registered in the "all" set: (a) through `afterAnswerStoredForTest` the file `replies/api-call-1.txt` holds the reply byte for byte and calls.jsonl has an `answer` line for api-call-1 (state `whole`, stored true, sha256 and bytes of the file, no text, no path) and no close line yet; after the send `out.answerFile` names that file and a keyed resend of api-call-1 is refused; a `max_tokens` stop gives `cut_off` and a refused reply `refused`; a 5xx without text gives no file and no `answer` line; (b) a planted `replies/api-call-2.txt` with other bytes stays unchanged and the answer goes to `api-call-2-2.txt`; (c) a failure with text and a cancel with text are stored; an empty reply stores nothing and writes no `answer` line; (d) `replies` made unwritable (a file of that name in its place): the outcome, the booking and the close line are as without the feature, `answerFile` empty, the `answer` line says stored false; (e) `markAnswerUsed` renames `api-call-1.txt` to `api-call-1.used.txt` and refuses `call-1.txt` and a file outside a `replies` folder; (f) `unusedAnswers` lists newest first, skips `.used`, gives a problem for a file it can't read, writes nothing; (g) `forgetAnswers` removes only that song's `replies`
- [x] T004 [US1] Build mg_core_tests through the token and run core.api_verb_route: red at the case's own checks (log red-core.log) (red-core.log at 963d652816: 13 own FAIL lines in answer_stored_first, line 600 in MG-3939 case)
- [x] T005 [US1] Store in `ApiVerbRoute::sendImpl` (src/ai/api_verb_route.cpp) right after `provider_->send` and `out.reply`: make `replies`, choose the first free name, write with writeTextAtomic to a new name only, set answerFile/answerStored, run the seam; then append the `answer` line, then settle and close as before (plan Design 1-2)
- [x] T006 [US1] Implement unusedAnswers, markAnswerUsed (name pattern guard) and forgetAnswers in src/ai/api_verb_route.cpp (plan Design 3)
- [x] T007 [US1] ApiRouteVerbTransport (src/gui/api_verb_transport.cpp): `out.replyFile = o.answerFile; out.replyFileComplete = o.answerStored;`
- [x] T008 [US1] core.api_verb_route green (log green-core.log)

## Phase 4: User Story 2 - back at the next opening (P1)

**Independent test**: child studio sends, the answer arrives, the child is killed before use; a new window opens the song.

- [x] T009 [P] [US2] In tests/gui/test_api_verb_route.cpp: a child that is killed once the answer is stored (built as mode `answer_kill` of mg_core_tests, api_verb_route_check); test `answerBackAfterKill`: reopen in a new window: the answer area holds the text, names the file, is marked not used, the panel status names the call, the stand-in counts 0 requests after the restart; `usedAnswerNotOfferedAgain`: after apply (or keep) the file is `.used.txt` and the next opening brings nothing back; `twoAnswersCounted`: two unused give the newest and a status sentence with 2 and the folder, after MG-4716's text; `readOnlyBringsBack`: read-only opening shows it and renames nothing
- [x] T010 [US2] Build test_api_verb_route and run it: red at its own checks (log red-gui.log) (red-gui.log: answerBackAfterKill said "returned", usedAnswerNotOfferedAgain no file, apiAnswerIsNotStoredByItself no route file)
- [x] T011 [US2] AiVerbPanel (src/gui/ai_verb_panel.{h,cpp}): `markAnswerUsed(answerBox_->routeFile())` where setApplied(true) and setKeptInSong(true) are set, for the Claude API transport; new `showKeptAnswer(text, file, callId)` with the contract's status text
- [x] T012 [US2] MainWindow (src/gui/mainwindow.cpp): after both `showOpenApiCalls` calls, bring back the newest unused answer into the AI verbs panel and add the contract's status sentences after the message that is there
- [x] T013 [US2] test_api_verb_route green, verbose kill test log (log green-gui.log, killtest.log)

## Phase 5: User Story 3 - the person controls the text (P2)

- [x] T014 [P] [US3] In tests/gui/test_api_verb_route.cpp: `deleteRemovesAnswerFiles` (answer area Delete with the question answered yes: file gone, record and song stay; the records dialog hook removes the answers); `notWritableStaysInWindow` (the write fails after the answer came: the box says only in this window and asks on close); `archiveHoldsNoAnswer` (a song archive made after a stored answer holds no `replies` file); `storedClosesWithoutQuestion` (a stored answer: closing and a new send ask nothing, analyze A4); `unreadableAnswerNamed` (a stored file that can't be read at opening: not shown, the status line names the file and reason, analyze A2); `newSongWindowStores` (the New song with AI window: the answer area names the file, analyze A5)
- [x] T015 [US3] Records dialog hook in src/gui/mainwindow.cpp also calls `forgetAnswers`
- [x] T016 [US3] Those tests green (log green-gui.log) (now mg5231-run/green9-test.log at 85469cee96)

## Phase 5b: the six faults of the outside reading (judge-5231-spec.md)

- [x] T021 [US2] Red tests: core `resend_after_answer_file` (an open call without an `answer` line, its file planted: the keyed resend is refused, 0 requests; `replies` that can't be listed refuses too); core `unusedAnswers` order (a newer refused text and an older whole answer: the whole one first, states read from the answer lines); window `sharedKeyNotBroughtBack` (an answer under `studio-song`, another plain song opened: nothing shown, the folder named); window `secondPanelDoesNotShowIt` (two panels built late: only the first shows it); window `refusedShownOnceThenSeen`
- [x] T022 [US2] Code: resendRefusal looks in `replies`; UnusedAnswer gains `state` and `applicable`, applicable first; the shared key is never brought back (window and transport); one claim per file per opening; a non-applicable text shown is marked seen except read-only; forgetAnswers removes only `api-call-*` files
- [x] T023 Plants P1-P5 as patches in C:/GIT/MidiGenesis-tmp/spec-handover/mg-5231/ (not run)

## Phase 5c: the second look (judge-5231-spec.md, "Second look")

- [x] T024 [US1] Red tests: core `answer_folder_probe` (an application data folder with non-ASCII letters: the send goes and the answer is stored; a `replies` folder that exists but where no file can be made (a folder in the probe's place): refused `route.api.answer_folder_unwritable`, 0 requests); window `refusalSentenceShown` (a file in the place of `replies`: the panel shows the refusal sentence, nothing sent); core order with a file without an `answer` line: after the whole one, before refused, `applicable` false, state empty; window `cantTellNotMarked` (its status says it can't be told, the file is not renamed); window `usedInAnotherWindow` (the file renamed by another window before Apply: the panel says so and the song doesn't change; a failed apply takes the mark back)
- [x] T025 [US1] Code: `pathToUtf8(probe)` in answerFolderUsable; only `whole` is applicable, can't-tell between whole and refused; panel status texts 5 and 6 of plan.md's owner list; the used mark before applying or keeping, taken back when that fails (text 14); the not-stored text 3; one constant for `studio-song`
- [x] T026 Find the cause of red2's SegFault in core.api_verb_route ("all"), name it, and show it gone in the green log

## Phase 5d: joined with MG-5239 and MG-5268 (converge.md)

- [x] T027 Merge a7cd5d1480 and read every place that both sides changed; one line per place in converge.md
- [x] T028 [US1] Test for the join in tests/ai/budget/api_verb_route_check.cpp (`otherModelsAnswerStoredCase`): a dearer model's refused answer is stored as it came before anything is booked, then its own price is booked, with a usage and without one
- [x] T029 [US1] Move test_mg4048_verb_reply_refused and core.shared_log to the new contract (the answer has its file, no record holds its words, one `answer` line per answer)
- [x] T030 [US2] Red test `markTakenBackWhenTheSongIsNotStored` in tests/gui/test_api_verb_route.cpp, then the code: `setApplied(false)` takes the used mark back (src/gui/ai_answer_box.h, ai_answer_box.cpp)
- [x] T032 [US1] Move the 11 functions of tests/gui/test_verb_reply_kept.cpp that use the Claude API route to the new contract (T029 forgot this file); converge.md says for each what it proves now
- [x] T033 [US2] Ruling 487. Red test `askAndDeclinedAreUsedOnceShown` in tests/gui/test_verb_reply_kept.cpp, then the code: an answer to Ask and a declined one are marked used once shown (src/gui/ai_verb_panel.cpp)
- [x] T034 [US2] Words of an answer that was brought back ("You can show or copy it"; Apply is off): checks in `latePanelBringsItBack`, `cantTellNotMarked` and `refusedShownOnceThenSeen`, then the texts; the status line says "The newest is shown" only when a panel shows it (`twoAnswersCounted`)
- [x] T035 [US2] Red test `secondSongInTheSameWindow` in tests/gui/test_api_verb_route.cpp, then the code: an answer is only given to a panel of its own song (src/gui/mainwindow.cpp, src/gui/ai_verb_panel.h)
- [x] T036 [US1] Core: a whole answer that came after Cancel is stored as `whole` (tests/ai/budget/api_verb_route_check.cpp, src/ai/api_verb_route.cpp)
- [x] T037 [US3] Red check in `recordsWithoutTextAreToldAndDeleted` (tests/gui/test_mg4207_session_record.cpp): the question of "Delete all records..." names the stored answers, No keeps them, Yes deletes them; then the sentence (src/gui/transcript_controls.cpp)
- [x] T038 [US2] Red test `askAfterCancelIsUsedOnceShown` in tests/gui/test_verb_reply_kept.cpp, then the code: an answer to Ask that arrived although the person pressed Cancel is marked used once shown (src/gui/ai_verb_panel.cpp)
- [x] T031 Own tests of MG-5231, MG-5239 and MG-5268 green in the joined tree, then the tests of the areas they touch (mg5231-run/green9-test.log and area9-test.log at 85469cee96)

## Phase 6: Plants and polish

- [x] T017 Write plants R1-R7 (plan.md) as patches in C:/GIT/MidiGenesis-tmp/spec-handover/mg-5231/ with the test each must turn red; not run here (coordinator's order)
- [x] T018 (gate 14, MG-1807 run 20261228T230637Z, test-product.log sha256 a774eb993d, takes the place of the named targeted.log, which was never written: all nine named tests are in it and Passed, and so are the list checks of T020, governance.test_audit_selftest and governance.interface_index; 5439 of 5439 passed) Targeted tests through the test token: core.api_verb_route, core.shared_log, core.budget_journal_faults, backlog.cap_0078.ac01_allow_keyed_resend_only_idempotency, test_api_verb_route, test_mg4207_session_record, test_mg4048_verb_reply_refused, test_verb_reply_kept, cli.proof_d_record, the list checks (log targeted.log)
- [x] T019 (`closeout/box-verdicts-g14.md`, outside reader: owner decisions 474 and 476 in `closeout/owner-answers-gate-12.txt`; this branch contains e40864441d, whose docs/guides/privacy-security.md holds A1 of wording-gate-12.md word for word (checked by text, line breaks aside), and 8b94a9fa79, the CLAUDE.md exception) Owner wording: the guide sentence of contracts/answer-file.md named in the report and in owner-texts-pointers.md; the guide is not changed before the owner's yes
- [x] T020 (`closeout/box-verdicts-g14.md`, outside reader at b8af58b861: last MG-5231 code commit dd8d212728 before lists commit e0f9d1cc16, later commits change only tests; governance.test_audit_selftest and interface_index green in gate 14, MG-1807 run 20261228T230637Z) Renew the generated lists (test audit, interface index) only where a check asks, as the last commit of its own

## Dependencies

T001 → T002 → (T003, T009, T014 in parallel) → T004/T010 red → T005-T007 → T008 → T011-T012 → T013 → T015 → T016 → T017-T020. T027 → T028-T030 → T032-T038 → T031.
US2 needs US1's store; US3 needs US1's file.

## Implementation strategy

MVP: US1 (the file before the answer is shown). Then US2 (lost work). US3 last.
