# Tasks: A stored paid answer is offered again until the person uses or discards it (MG-5284)

**Input**: Design documents from `specs/5284-mg-5284-stored-answers-offered-again/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/stored-answer-offer.md, quickstart.md

**Tests**: test-first (owner rule and the brief). Every test task comes before its code and is committed alone; each must go red
with its own failure before the code, then green. Plants are patches in C:/GIT/MidiGenesis-tmp/spec-handover/mg-5284/, logs in
spec-handover/mg-5284/. A box is ticked only from its log or a reader's written report, naming the source.

## Phase 1: Setup

- [ ] T001 Merge the integration tip that holds MG-5231, MG-4803 (with MG-5277) and ruling 450 into feat/mg-5284-answers-offered-again; re-read the code places of research.md (takeForUse before keep and importChart, `call_record`, `storeAnswer`'s state, `releaseKeptAnswerClaims`, `offerUnusedApiAnswers`) and correct research.md where they moved
- [ ] T002 Register the new tests: `backlog.mg_5284.<case>` running `mg_core_tests api_verb_route_check <case>` in tests/core/CMakeLists.txt (PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \\(<case>\\)", TIMEOUT 300, MG_API_VERB_ROUTE_TEMP), and `backlog.mg_5284.<case>` running `mg_studio_tests test_mg5284_answers_offered_again <case>` in tests/qt/CMakeLists.txt (offscreen, RUN_SERIAL like test_mg4803_paid_answer_kept because children are stopped mid-send)

## Phase 2: Foundational (route, Qt-free; blocks every story)

- [ ] T003 [P] Tests first in tests/ai/budget/api_verb_route_check.cpp, case `request_facts`: an opening line carries `verb` (`create|ask|section_edit|global_change`), and for Section edit `base_revision` and `bars` `[first, last]` (1-based), for Global change `base_revision`; no text and no path in calls.jsonl; an older opening line without them reads as facts unknown in `unusedAnswers`
- [ ] T004 [P] Tests first, case `taken_state`: `takeAnswer` unused → `.taken.txt` and false for a file that isn't unused; `settleTaken` taken → `.used.txt`; `giveBackTaken` taken → unused; `unusedAnswers` lists taken files with `taken` true; none of them writes a call record line or touches the budget journal
- [ ] T005 [P] Tests first, case `answer_order`: applicable (whole, known facts, Create or edit) first, newest first; then whole answers with unknown facts; then Ask and declined; then refused or cut-off; an older applicable answer is first although a newer question answer exists (F1)
- [ ] T006 [P] Tests first, case `whole_after_cancel`: an answer whose text ended with the model's own end of turn is stored `whole` also when the person pressed Cancel after it; one cut by MaxTokens or a broken stream stays `cut_off` (FR-008, F4)
- [ ] T007 [P] Tests first, case `new_song_answers`: `newSongAnswers` lists unused and taken answers of keys whose opening lines say `no_stored_song` and that hold no `song-stored` mark, newest first; `markSongStored` writes `projects/<key>/song-stored` (empty, atomic) and the key's answers leave the list; songs without a workspace (`studio-song`) are never listed (FR-009)
- [ ] T008 `RequestFacts` and `send(..., facts)` writing the opening line's facts in include/midigenesis/ai/api_verb_route.h and src/ai/api_verb_route.cpp (makes T003 green)
- [ ] T009 `takeAnswer`, `settleTaken`, `giveBackTaken`, the `taken` field and the facts in `UnusedAnswer`, and the order of plan.md Design 5 in `unusedAnswers`, in include/midigenesis/ai/api_verb_route.h and src/ai/api_verb_route.cpp (makes T004 and T005 green)
- [ ] T010 The answer's state from the stop reason, not from the Cancel, in `storeAnswer` in src/ai/api_verb_route.cpp (makes T006 green)
- [ ] T011 `newSongAnswers` and `markSongStored` in include/midigenesis/ai/api_verb_route.h and src/ai/api_verb_route.cpp (makes T007 green)
- [ ] T012 The transport passes the facts and the new fields: `ApiRouteVerbTransport` in src/gui/api_verb_transport.h and src/gui/api_verb_transport.cpp; the panel gives its verb, `input_.baseRevision` and the section's bars when it sends, in src/gui/ai_verb_panel.cpp

**Checkpoint**: route cases green; nothing in the window changed yet.

## Phase 3: User Story 1 - A brought-back answer can be applied (P1)

**Goal**: a whole Create, Section edit or Global change answer brought back at opening is applied through the same checks, with no send.
**Independent test**: send with the stand-in, stop the program after the answer arrived (a child of the test binary), open the song, apply.

- [ ] T013 [US1] Tests first in tests/gui/test_mg5284_answers_offered_again.cpp (new; offscreen, scripted stand-in, `QProcess` child of `mg_core_tests` stopped after the answer is stored): `createBroughtBackApplied` (preview and Apply as fresh, with the same number of presses as a fresh answer, counted (SC-003); the song is made; the stand-in counts 1 send in all), `editBroughtBackApplied` (same bars, same locks), `editBroughtBackStale` (song changed: refused with `candidate.stale`'s words, nothing written, the answer still there), `factsUnknownNotApplicable` (an older opening line: show, copy, save, delete; the reason in the status line)
- [ ] T014 [US1] `showKeptAnswer` builds the request from the facts and the open song and feeds the stored text into `reply` as a result that was not sent (`broughtBack`), the transport not called, in src/gui/ai_verb_panel.cpp and src/gui/ai_verb_panel.h; the words of contracts/stored-answer-offer.md
- [ ] T015 [US1] Plant P1 (`broughtBack` skips the chart check) and P2 (the base revision isn't compared) as patches; each turns its own case red with its own failure; logs in spec-handover/mg-5284/

## Phase 4: User Story 2 - A stop between the stored song and the used mark loses nothing and writes nothing twice (P1)

**Goal**: the file is taken before keep or apply, marked used only once the song holds the answer, and every opening resolves a taken file.
**Independent test**: plant a stop before the song is stored and one after it; open the song each time.

- [ ] T016 [US2] Tests first in tests/gui/test_mg5284_answers_offered_again.cpp: `stopBeforeStoreOffered` (Create, Section edit, Global change: a child stopped after the take and before the store; the next opening gives the file back and offers it), `stopAfterStoreHeldOnce` (stopped after the store and before the mark: the next opening marks it used, nothing offered, the change in the song once), `keptCandidateBothStops` (the same for a kept candidate), `alreadyHeldRefused` (applying or keeping again what the song holds is refused with "This answer is in the song already. Nothing was changed.")
- [ ] T017 [US2] `takeForUse` renames to taken and the used mark moves after the store (`setKeptInSong`, `setApplied`, `songStored`) in src/gui/ai_answer_box.cpp and src/gui/ai_answer_box.h; a failure gives the file back (MG-5231 FR-017)
- [ ] T018 [US2] Resolve taken files at the opening of a writing window before the offer (held: a candidate names the request, or the head's kept chart text equals the answer's chart; else given back) and refuse a second keep or apply of a held answer, in src/gui/mainwindow.cpp (`offerUnusedApiAnswers`) and src/gui/ai_verb_panel.cpp
- [ ] T019 [US2] Plant P3 (settle before the store) and P4 (no resolve at opening) as patches; each turns its own case red; logs in spec-handover/mg-5284/

## Phase 5: User Story 3 - A new song's answer is not lost (P1)

**Goal**: the New song with AI window offers the answers of new songs that were never stored.
**Independent test**: Create in the New song window, stop before the song is stored, start again and make the window.

- [ ] T020 [US3] Tests first in tests/gui/test_mg5284_answers_offered_again.cpp: `newSongAnswerOffered` (offered in the New song window with the count and folder in the status line; 0 sends), `newSongStoredNotOffered` (applied and stored: not offered again; the `song-stored` mark is there), `newSongStoredUnappliedOfferedInSong` (stored without applying it: not in the New song window any more, offered when that song opens), `newSongAppliedNotStored` (applied, the window closed without storing: given back and offered by the next New song window), `noCrossOffer` (a song's panel never shows a new song's answer, and the New song window never a song's, F7)
- [ ] T021 [US3] The New song window offers `newSongAnswers` when it is made and writes `markSongStored` when its song is stored, in src/gui/ai_new_song_window.cpp and src/gui/ai_new_song_window.h; `offerUnusedApiAnswers` skips a panel of a song in memory in src/gui/mainwindow.cpp
- [ ] T022 [US3] Plant P5 (`newSongAnswers` ignores the `song-stored` mark) as a patch; red with its own failure; log in spec-handover/mg-5284/

## Phase 6: User Story 4 - What the person discarded stays discarded, and nothing hides an unused answer (P2)

**Goal**: Discard marks used; claims last as long as a panel holds the answer; order of T005 in the window.
**Independent test**: discard, reopen; an older Create answer behind a newer question answer; a second panel.

- [ ] T023 [US4] Tests first in tests/gui/test_mg5284_answers_offered_again.cpp: `discardNotOffered` (no question; the panel says where the file stays; not offered at the next opening; the file is there as `.used.txt`), `olderCreateBeforeQuestion` (F1), `wholeAfterCancelApplicable` (F4 in the window), `secondPanelDoesNotOffer` (F6), `readOnlyShowsOnly` (offered and shown, Apply off with the reason, no file renamed, a taken file shown as taken); ruling 487 (an Ask or declined answer marked once shown) stays covered by `backlog.mg_5231.*`, run in T027
- [ ] T024 [US4] `Choice::Discard` marks used and says where the file stays, in src/gui/ai_answer_box.cpp; claims end when their panel lets the answer go (not at each opening) in src/gui/ai_verb_panel.cpp; read-only rules in src/gui/ai_verb_panel.cpp
- [ ] T025 [US4] Plant P6 (Discard leaves the file unused) as a patch; red with its own failure; log in spec-handover/mg-5284/

## Phase 7: Polish and cross-cutting

- [ ] T026 The guide docs/guides/ai-composer.md ("The answer in the AI panel"): a brought-back answer can be applied; Discard puts it aside; the New song window offers a new song's answer; the words listed for the owner in C:/GIT/MidiGenesis-tmp/closeout/ (contract's words)
- [ ] T027 Build through the build token (named targets mg_core, mg_gui, mg_core_tests, mg_studio_tests) and run the targeted tests through the test token: `backlog.mg_5284.*`, `backlog.mg_5231.*`/`core.mg5231_*`, `backlog.mg_4803.*`, `api_verb_route_check` all, test_api_verb_route, the ai and qt area tests, the reopen user path offscreen with a kill and restart (nothing sent twice, the answer back once), and `ctest --preset agent-ninja-product` (tests/ and CMake changed); log paths in the report
- [ ] T028 Generated lists (UI inventory, interface index, test audit) in a separate last commit; convergence by another agent on that commit

## Dependencies

- T001 → T002 → Phase 2 → stories. T003-T007 (tests) before T008-T011; T012 after T008.
- US1 needs T008, T009, T012. US2 needs T009 (taken state). US3 needs T011. US4 needs T009 and T010.
- US2 before US1's Apply goes live in the product (an applied brought-back answer must be marked only after the store), so build US2's T017 before T014 lands, or both in one part.

## Parallel examples

- T003, T004, T005, T006, T007: different cases in one test file, written together in one commit.
- After Phase 2: US3 (src/gui/ai_new_song_window.*) beside US4's Discard (src/gui/ai_answer_box.cpp) once US2's changes to that file are in.

## Implementation strategy

MVP: Phase 2 + US2 (nothing lost, nothing twice), then US1 (apply), US3 (new songs), US4. One part for the gate; plants P1-P6
each red before the code and green after.
