# Tasks: A stored paid answer is offered again until the person uses or discards it (MG-5284)

**Input**: Design documents from `specs/5284-mg-5284-stored-answers-offered-again/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/stored-answer-offer.md, quickstart.md

**Tests**: test-first (owner rule and the brief). Every test task comes before its code and is committed alone; each must go red
with its own failure before the code, then green. Plants are patches in C:/GIT/MidiGenesis-tmp/spec-handover/mg-5284/, logs in
spec-handover/mg-5284/. A box is ticked only from its log or a reader's written report, naming the source.

## Phase 1: Setup

- [ ] T001 Merge the integration tip that holds MG-5231 (e954205230), MG-4803 with MG-5277 (a8c2edc4a4 or its successor), its predecessor MG-5306 (feat/mg-5306-running-studio-mark) and ruling 450 into feat/mg-5284-answers-offered-again; no commit read so far holds both, so this comes first. Re-read the code places of research.md (takeForUse before keep and importChart, `call_record`, `answerName`, `forgetAnswers`, `answerOnDisk`, `giveBackNeverSent`, `resendRefusal`, `storeAnswer`, `openCallsInKey`, `recordOutcome`, `releaseKeptAnswerClaims`, `offerUnusedApiAnswers`, `earliestRunningStart`, `writeSongFolder`) and correct research.md where they moved
- [ ] T002 Register the new tests: `backlog.mg_5284.<case>` running `mg_core_tests api_verb_route_check <case>` in tests/core/CMakeLists.txt (PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \\(<case>\\)", TIMEOUT 300, MG_API_VERB_ROUTE_TEMP), and `backlog.mg_5284.<case>` running `mg_studio_tests test_mg5284_answers_offered_again <case>` in tests/qt/CMakeLists.txt (offscreen, RUN_SERIAL like test_mg4803_paid_answer_kept because children are stopped mid-send)

## Phase 2: Foundational (route, Qt-free; blocks every story)

- [ ] T003 [P] Tests first in tests/ai/budget/api_verb_route_check.cpp, case `request_facts`: an opening line carries `verb` (`create|ask|section_edit|global_change|brief`), `branch`, for an edit `base_revision`, for a Section edit `occurrence`, `lanes` (fixed codes) and `ticks` `[first, last]`, for a Global change `fields`, for Create `dialect`; no text and no path in calls.jsonl (a track name typed by the person never appears); an older opening line without them reads as facts unknown in `unusedAnswers`
- [ ] T004 [P] Tests first, case `taken_state`: `takeAnswer(key, call)` unused → `.<ms>.taken.txt` (the take time in the name, N9) and a refusal for a file that isn't unused; `settleTaken` taken → `.used.txt`; `giveBackTaken` taken → unused; `unusedAnswers` lists taken files with `taken` true and the key; none of them writes a call record line or touches the budget journal
- [ ] T005 [P] Tests first, case `taken_name_known`: one check for each of `forgetAnswers` (a taken answer's text is removed: privacy), `answerOnDisk`, `giveBackNeverSent`, `resendRefusal` and `storeAnswer`'s name check (each sees a taken answer: money) (FR-015, M2)
- [ ] T006 [P] Tests first, case `whole_after_cancel`: a guard test only; an answer whose text ended with the model's own end of turn is stored `whole` also after Cancel; one cut by MaxTokens or a broken stream stays `cut_off` (FR-008, built by MG-5231, M1)
- [ ] T007 [P] Tests first, case `new_song_answers`: `newSongAnswers` lists unused and taken answers of keys whose opening lines say `no_stored_song` and whose `song-stored` mark isn't complete, newest first, each with its key; `markSongStoring` then `markSongStored` write `projects/<key>/song-stored` ("being stored in <id>", then complete; only the id, no path) and the key's answers leave the list only when complete; songs without a workspace (`studio-song`) are never listed (FR-009, S2)
- [ ] T008 [P] Tests first, case `kept_line_open_list`: a booked call whose answer file is stored and that has a kept line (`in_song`, `file`, `dropped` or `told`) leaves the open list, its amount still booked (ruling 498); no closing line is written (N6); `recordOutcome` and the kept line go to the answer's key, not the transport's present song (FR-014, FR-016, S4, M5)
- [ ] T009 [P] Tests first, case `taken_give_back`: a new song's taken file found by another studio is given back (`giveBackFoundTaken`) only when every studio running at its take time has ended (a child studio of `mg_core_tests` still running: stays taken; ended: given back); a child studio that takes an answer and never sends keeps it taken while it runs (N1); the taker gives it back at once (`giveBackTaken`, N2); when that can't be told, or the take time can't be read from the name, it stays taken (FR-009, S3, ruling 508, N9)
- [ ] T011 `RequestFacts` and `send(..., facts)` writing the opening line's facts in include/midigenesis/ai/api_verb_route.h and src/ai/api_verb_route.cpp (makes T003 green)
- [ ] T012 `takeAnswer` (marks the studio as running first and refuses when it can't, N1; the take time in the name, N9), `settleTaken`, `giveBackTaken` (the taker's own, N2), `giveBackFoundTaken` (FR-009's rule) by key and call with the take time, the `taken`, `takenAt`, `key` fields and the facts in `UnusedAnswer`; `.taken.txt` known to `answerName` and so to `forgetAnswers`, `answerOnDisk`, `giveBackNeverSent`, `resendRefusal` and `storeAnswer`'s name check; `openCallsInKey` lets a booked call with a kept line go also when its file is stored (no closing line, N6); markStudioRunning says whether it worked (N1); the give-back rule through `earliestRunningStart`, in include/midigenesis/ai/api_verb_route.h and src/ai/api_verb_route.cpp (makes T004, T005, T008 and T009 green)
- [ ] T013 `newSongAnswers`, `markSongStoring` and `markSongStored` in include/midigenesis/ai/api_verb_route.h and src/ai/api_verb_route.cpp (makes T007 green)
- [ ] T014 The transport passes the facts and the new fields and writes `recordOutcome` to the answer's key: `ApiRouteVerbTransport` in src/gui/api_verb_transport.h and src/gui/api_verb_transport.cpp; the panel gives its verb, branch, `input_.baseRevision`, the occurrence, lanes and ticks, the permitted fields and the dialect when it sends, in src/gui/ai_verb_panel.cpp; the brief part sends with `brief` in src/gui/ai_proof_e_panel.cpp (M4)

**Checkpoint**: route cases green; nothing in the window changed yet.

## Phase 3: User Story 1 - A brought-back answer can be applied (P1)

**Goal**: at the opening a brought-back answer is only checked and shown; a whole Create, Section edit or Global change answer is then applied with one press of Apply, with no send.
**Independent test**: send with the stand-in, stop the program after the answer arrived (a child of `mg_core_tests` stopped in the route), open the song, apply.

- [ ] T015 [US1] Tests first in tests/gui/test_mg5284_answers_offered_again.cpp (new; offscreen, scripted stand-in): `openingWritesNothing` (song, its candidates and the answer file byte for byte unchanged after the opening, also in a read-only window; nothing taken), `createBroughtBackApplied` (preview and Apply as fresh, one press of Apply counted (SC-003); the song is made; the stand-in counts 1 send in all), `editBroughtBackApplied` (same occurrence, lanes and ticks, same locks), `editBroughtBackStale` (song changed: said at the opening beside the answer, Apply off, nothing written, the answer still there), `wrongBranch` (made on another branch, or the branch is gone: said at the opening, Apply off), `modelNamedFromRecord` (the candidate names the opening line's model, not the transport connected now; "not recorded" when it can't be read), `labelNotTheBoxText` (the candidate's label says "Answer <call> brought back", never the sentence in the box), `factsUnknownNotApplicable` (an older opening line: show, copy, save, delete; the reason in the status line), `refusedByCheckBehindUsable` (an answer the check refuses is shown with the reason only when no usable one waits)
- [ ] T016 [US1] A request builder from the recorded facts and the song at the base revision, without a sentence and without a question; checks that need the sentence (`namedPart`, the sentence's musical intent) shown as not checked, which alone never turns Apply off; a candidate kept from it names the opening line's call and sha256, never the rebuilt request's (N7), in src/gui/ai_verb_panel.cpp and src/gui/ai_verb_panel.h (FR-003, S6)
- [ ] T017 [US1] `showKeptAnswer` only checks and shows at the opening (no `reply`, no keep, no take, no send); Apply takes the file and keeps the candidate or asks before replacing the song; the order of plan.md Design 5 after the check; the words of contracts/stored-answer-offer.md, in src/gui/ai_verb_panel.cpp and src/gui/ai_verb_panel.h (FR-003, FR-007, S1, M3)
- [ ] T018 [US1] Plant P1 (a brought-back answer skips the chart check) and P2 (the base revision isn't compared) as patches, only after the owner's own yes (as MG-5306's spec); each turns its own case red with its own failure; logs in spec-handover/mg-5284/

## Phase 4: User Story 2 - A stop between the stored song and the used mark loses nothing and writes nothing twice (P1)

**Goal**: the file is taken on Apply, marked used only once the song holds the answer, and every opening resolves a taken file.
**Independent test**: plant a stop before the song is stored and one after it, in a child of `mg_studio_tests`; open the song each time.

- [ ] T019 [US2] Tests first in tests/gui/test_mg5284_answers_offered_again.cpp: `stopBeforeStoreOffered` (Create, Section edit, Global change: a child of `mg_studio_tests` stopped after the take and before the store; the next opening gives the file back and offers it), `stopAfterStoreHeldOnce` (stopped after the store and before the mark: the next opening marks it used, writes `in_song`, nothing offered, the change in the song once), `keptCandidateBothStops` (the same for a kept candidate), `markFailedThenEdited` (the mark failed and the person edited the song after: still held, through an earlier version on that branch), `repeatedCallNumber` (a candidate of an old call 7 with another request sha256 doesn't hold a new answer 7), `discardedCandidateHolds`, `alreadyHeldRefused` (applying or keeping again what the song holds is refused with "This answer is in the song already. Nothing was changed.")
- [ ] T020 [US2] `takeForUse` renames to taken on Apply for a brought-back answer, and before the candidate is stored for a fresh edit answer, as today (N5); the used mark moves after the store (`setKeptInSong`, `setApplied`, `songStored`) in src/gui/ai_answer_box.cpp and src/gui/ai_answer_box.h; a failure gives the file back at once (`giveBackTaken`, MG-5231 FR-017, N2); the kept line `in_song` once the song holds it
- [ ] T021 [US2] Resolve taken files at the opening of a writing window before the offer (held: a candidate names the request by call and sha256, or a version on the recorded branch holds the chart; else given back) and refuse a second keep or apply of a held answer, in src/gui/mainwindow.cpp (`offerUnusedApiAnswers`) and src/gui/ai_verb_panel.cpp
- [ ] T022 [US2] Plant P3 (settle before the store) and P4 (no resolve at opening) as patches, only after the owner's own yes; each turns its own case red; logs in spec-handover/mg-5284/

## Phase 5: User Story 3 - A new song's answer is not lost (P1)

**Goal**: the New song with AI window offers the answers of new songs that were never stored, and a stored one is found through its mark.
**Independent test**: Create in the New song window, stop before the song is stored, start again and make the window.

- [ ] T023 [US3] Tests first in tests/gui/test_mg5284_answers_offered_again.cpp: `newSongAnswerOffered` (offered in the New song window with the count and folder in the status line; 0 sends), `newSongStoredNotOffered` (applied and stored: not offered again; the `song-stored` mark is complete and names the stored song's id), `newSongStoredUnappliedOfferedInSong` (stored without applying it: not in the New song window any more, found through the mark and offered when that song opens), `stopBetweenFolderAndMark` (the mark says "being stored": the next start finds the song and its chart and doesn't offer the answer again), `newSongAppliedNotStored` (applied, the window closed without storing: given back and offered by the next New song window), `secondStudioLeavesTaken` (a second studio, or a second New song window, while the first still runs: the taken file stays taken and is named), `noCrossOffer` (a song's panel never shows a new song's answer, and the New song window never a song's)
- [ ] T024 [US3] The New song window offers `newSongAnswers` when it is made and writes the two-step mark for the key of the answer that went into the stored song and for its own key, in src/gui/ai_new_song_window.cpp and src/gui/ai_new_song_window.h; the next start resolves an incomplete mark by looking for the id in the songs folder and among the recent songs (N4); a window closed without storing gives its taken answer back at once (N2); a Section edit or Global change of a new song is only shown (N3); claims by key and call
- [ ] T025 [US3] Plant P5 (`newSongAnswers` ignores the `song-stored` mark) as a patch, only after the owner's own yes; red with its own failure; log in spec-handover/mg-5284/

## Phase 6: User Story 4 - What the person discarded stays discarded, and nothing hides an unused answer (P2)

**Goal**: Cancel and "Put aside" discard; claims last as long as a panel holds the answer; the order after the check in the window.
**Independent test**: discard, reopen; an older Create answer behind a newer question answer; a second panel.

- [ ] T026 [US4] Tests first in tests/gui/test_mg5284_answers_offered_again.cpp: `cancelResultDiscards` and `putAsideDiscards` (what the person presses: no question; the panel says where the file stays; `dropped` written; not offered at the next opening; the file is there as `.used.txt`), `newSendNotDiscard` (a new Send, closing the window or the studio: offered again), `olderCreateBeforeQuestion` (F1), `wholeAfterCancelApplicable` (F4 in the window, guard), `secondPanelDoesNotOffer` (F6), `readOnlyShowsOnly` (offered and shown, Apply off with the reason, no file renamed, a taken file shown as taken), `questionToldOnce` (a brought-back Question gets `told` once shown); ruling 487 stays covered by `backlog.mg_5231.*`, run in T030
- [ ] T027 [US4] Cancel of the result and "Put aside" mark used, write `dropped` and say where the file stays, in src/gui/ai_answer_box.cpp and src/gui/ai_verb_panel.cpp (`cancelResult`); saving writes `file`; claims end when their panel lets the answer go (not at each opening) in src/gui/ai_verb_panel.cpp; read-only rules in src/gui/ai_verb_panel.cpp
- [ ] T028 [US4] Plant P6 (Cancel leaves the file unused) as a patch, only after the owner's own yes; red with its own failure; log in spec-handover/mg-5284/

## Phase 7: Polish and cross-cutting

- [ ] T029 The guides: docs/guides/ai-composer.md ("The answer in the AI panel"): a brought-back answer can be applied; Cancel puts it aside; the New song window offers a new song's answer; and docs/guides/privacy-security.md: "The record of requests also holds which action asked, the branch, the version, the bars and the lanes. It holds no text." (privacy words, for the owner's yes); the words listed for the owner in C:/GIT/MidiGenesis-tmp/closeout/ (contract's words)
- [ ] T030 Build through the build token (named targets mg_core, mg_gui, mg_core_tests, mg_studio_tests) and run the targeted tests through the test token: `backlog.mg_5284.*`, `backlog.mg_5231.*`/`core.mg5231_*`, `backlog.mg_4803.*`, `backlog.mg_5277.*`, `api_verb_route_check` all, test_api_verb_route, the ai and qt area tests, the reopen user path offscreen with a kill and restart (nothing sent twice, the answer back once), and `ctest --preset agent-ninja-product` (tests/ and CMake changed); log paths in the report
- [ ] T031 Generated lists (UI inventory, interface index, test audit) in a separate last commit; convergence by another agent on that commit

## Dependencies

- T001 → T002 → Phase 2 → stories. T003-T009 (tests) before T011-T013; T014 after T011.
- US1 needs T011, T012, T014. US2 needs T012 (taken state). US3 needs T012 and T013. US4 needs T012.
- US2 before US1's Apply goes live in the product (an applied brought-back answer must be marked only after the store), so build US2's T020 before T017 lands, or both in one part.
- T010 of the earlier list is gone: F4 is built by MG-5231 (M1); its guard test is T006.

## Parallel examples

- T003 to T009: different cases in one test file, written together in one commit.
- After Phase 2: US3 (src/gui/ai_new_song_window.*) beside US4's Cancel (src/gui/ai_answer_box.cpp) once US2's changes to that file are in.

## Implementation strategy

MVP: Phase 2 + US2 (nothing lost, nothing twice), then US1 (check at opening, apply on press), US3 (new songs), US4. One part for the
gate; plants P1-P6 each red before the code and green after.
