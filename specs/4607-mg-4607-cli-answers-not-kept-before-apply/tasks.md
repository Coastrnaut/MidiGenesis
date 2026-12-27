# Tasks: Claude Code answers are not kept before Apply (MG-4607)

**Tests**: required (SC-001..SC-004), written first and seen red. Boxes ticked only from the implementer's own logs, by hand.

## Phase 1: Setup (owner gate)

- [ ] T001 Record the owner's decision with its time in specs/4607-mg-4607-cli-answers-not-kept-before-apply/spec.md: follow the new rule (FR-001..FR-007, with the FR-007 sentences) or keep the earlier decisions (FR-008 text only); build nothing before it

## Phase 2: Foundational

- [ ] T002 List every test that expects an answer or stream file (search tests/gui for `answers()`, `replies/`, `replyFile`, `stream.jsonl`) and write the list into the T013 commit message plan in tasks.md notes

## Phase 3: User Story 1 - No answer text on disk while transcripts are off (P1)

**Independent Test**: tests/gui/test_verb_reply_kept.cpp with the stand-in Claude Code program and a planted phrase.

- [ ] T003 [P] [US1] Write the no-file test for New song with AI (before and after Apply; search the test data and project folders for the planted phrase) in tests/gui/test_verb_reply_kept.cpp; see it red
- [ ] T004 [P] [US1] Write the same test for the AI verbs tab (apply and discard) in tests/gui/test_verb_reply_kept.cpp; see it red
- [ ] T005 [P] [US1] Write the unused-answer test (Cancel after a complete answer, failed check): no answer file, no stream file, call record has hash and outcome only, in tests/gui/test_mg4048_verb_reply_refused.cpp; see it red
- [ ] T006 [P] [US1] Write the kill test: answer arrives, process stops before Apply, restart shows the stored musical result and sends nothing (SC-004), in tests/gui/test_verb_reply_kept.cpp; see it red
- [ ] T007 [US1] Remove the answer-file write at src/qt/cli_studio_route.cpp:821-822; keep `replySha` in the call record (FR-001, FR-005)
- [ ] T008 [US1] Remove the answer and stream writes in keepCliReplyAndStream (src/qt/cli_studio_route.cpp:99-108); record `reply_kept` as kept in the window only (FR-002)
- [ ] T009 [US1] Leave replyFile empty in src/gui/cli_verb_transport.cpp:115-124 so the panel uses its "only in this window" sentence (src/gui/ai_verb_panel.cpp:382-384)
- [ ] T010 [US1] Confirm the musical result is stored before display on both entry points (FR-004) and that closing a window with an unused paid answer asks first; add the check to T006 if missing

## Phase 4: User Story 2 - Transcripts on keeps answers encrypted (P2)

- [ ] T011 [P] [US2] Write the transcripts-on tests (only ciphertext in the workspace transcript table; cipher missing leaves nothing and tells the person; an answer over 1 MiB is not kept and the window says so, nothing cut) in tests/gui/test_verb_reply_kept.cpp; see them red
- [ ] T012 [US2] Store the redacted answer with keepExchangeTranscript (include/midigenesis/workspace/transcripts.h:133) and the DPAPI cipher for the call's audit row when the song's transcripts are on (`TranscriptSettings.enabled`, include/midigenesis/workspace/transcripts.h:41-44, which keepExchangeTranscript checks; not the provider studio's transcriptRetentionDays); on failure store nothing and say so (FR-003)

## Phase 5: User Story 3 - The texts say what is kept (P1)

- [ ] T013 [US3] Replace the MG-4398 consent sentence and src/gui/ai_new_song_window.cpp:44 with the owner-approved FR-007 sentences; flip each test of T002 in the same commit, named in the message (FR-009)
- [ ] T014 [P] [US3] Update docs/guides/ai-composer.md and docs/guides/privacy-security.md where they say answers are stored as readable text

## Phase 6: Polish

- [ ] T015 Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4607-answer-file.patch (restore the `.txt` write at cli_studio_route.cpp:821-822); T003 and T004 turn red and no other test; keep the CTest log beside it
- [ ] T019 Write and run the other SC-003 plants beside T015, each with its CTest log: planted-4607-failed-send-files.patch (restore the `.txt`/`.stream.jsonl` writes of keepCliReplyAndStream, :99-108; T005 red), planted-4607-text-in-record.patch (answer text in the call record; T005 red), planted-4607-plaintext-fallback.patch (transcripts on, cipher missing, a plain copy written; T011 red); never in the repository
- [ ] T016 Check the API route keeps no answer files and name the result in the converge table (spec Assumptions)
- [ ] T017 Run `ctest --preset agent-ninja-release -R "verb_reply_kept|ai_verbs|mg4048|other_song_asks" -j 8` and the studio suite through the test token; tick from that log only
- [ ] T018 Converge table (FR/SC to entry point, file:line, registered test) for the outside converge; report the MG-179 store finding (plan) to the lead

## Dependencies

T001 first; T002 before T013; tests before code; US2 after US1 (same file); US3 last with the test flips.

## Parallel examples

T003-T006 are separate test functions; T011 and T014 can be written alongside.

## Implementation strategy

MVP is US1 plus US3 (behaviour and texts together, so no text is untrue at any commit).
