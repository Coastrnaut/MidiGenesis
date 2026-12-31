# Tasks: Studio sends leave a trace before they start (MG-4610)

**Tests**: required, written first. Stand-in program only. Boxes ticked by hand from the implementer's own logs. T001 to T009, T011, T012 and T014 moved to
MG-4789 with User Story 1; the numbers aren't used again.

## Phase 1: User Story 3 - A Claude Code verb send leaves a trace before it starts (P1)

**Goal**: no Claude Code send of the studio without a saved line. **Independent Test**: stop the studio during a send, start again.

- [ ] T015 [P] [US3] Write tests/qt/test_claude_cli_intent.cpp with the stand-in tests/tools/fake_claude_cli.cpp: line saved while it runs, closed by success,
  failure and stop, folder that can't be written, record that can't be saved, no folder, running call, torn last line, unreadable record line, answer file
  that can't be saved (`reply_kept` keeps its word), no request text, two programs with 200 lines each
- [ ] T016 [P] [US3] Write the user-path test tests/gui/test_cli_verb_intent.cpp (child process, offscreen): Send in "New song with AI" and in the panel of a saved
  song, end the studio after the start, start again, notice, start count 1, "Mark as seen", start again (SC-004)
- [ ] T017 [US3] Add line format, reader and "seen" line in include/midigenesis/ai/cli_intents.h and src/ai/provider/cli_intents.cpp, Qt-free, fields exactly as
  data-model.md ("No other field is written"); intents, then locks, then records
- [ ] T018 [US3] Write the line as the last step of `beforeStart`, with the lock, in src/qt/cli_studio_route.cpp (FR-010, FR-011); use
  `projects/studio-song` for an empty folder (FR-016)
- [ ] T022 [US3] Pass "the song is in memory" from src/gui/ai_verb_panel.cpp and src/gui/brief_editor.cpp through src/gui/ai_verb_transport.h and
  src/gui/cli_verb_transport.cpp to the route; the line then goes into `studio-song` (FR-018)
- [ ] T023 [US3] Write intents and records with `appendRecordLine` (MG-4774) in src/qt/cli_studio_route.cpp and src/ai/provider/cli_intents.cpp, which also
  starts a fresh line after a torn one (FR-020)
- [ ] T019 [US3] Put the id into every call record; look at the result of saving record, answer and stream; give the panel its sentence, in
  src/qt/cli_studio_route.cpp, src/gui/cli_verb_transport.cpp, src/gui/ai_verb_panel.cpp and src/gui/brief_editor.cpp (FR-012, FR-013, FR-019)
- [ ] T020 [US3] Name the calls at the start of the studio and at song opening, with the button "Mark as seen", in src/gui/cli_open_calls.cpp and
  src/gui/mainwindow.cpp; a line in the status bar where no question is asked (FR-014, FR-015, FR-017)
- [ ] T021 [US3] Plant each fault of the table "Planted faults of User Story 3"; keep patch and CTest log in
  C:/GIT/MidiGenesis-tmp/spec-uncertain/planted/

- [ ] T025 [US3] Give `readCliIntents` the option that returns calls marked as seen (FR-017), in include/midigenesis/ai/cli_intents.h and
  src/ai/provider/cli_intents.cpp, with a row in tests/qt/test_claude_cli_intent.cpp
- [ ] T026 [US3] Say when the call is named again, and "arrived" instead of "answered", in src/gui/cli_verb_transport.cpp and src/gui/cli_open_calls.cpp; test the panel's
  sentences for a lost text and a lost record, with a saved and an unsaved song, in tests/gui/test_verb_reply_kept.cpp

## Phase 2: User Story 2 - The guide says what a verb send keeps (P2)

- [ ] T010 [US2] Correct the verb row of docs/guides/ai-composer.md, "What is saved and when", and add `intents.jsonl` to the file table of
  docs/guides/privacy-security.md; read the route again first (FR-006)

## Phase 3: Polish

- [ ] T013 Run `ctest --preset agent-ninja-release -R "claude_cli_intent|cli_verb_intent|claude_cli|verb_reply_kept|shared_log" -j 8` and the product guards through
  the test token; confirm that the intent line holds no request text; converge table in specs/4610-mg-4610-studio-sends-journal-intent/ by the outside judge
- [ ] T024 When MG-4716 joins: put both groups into one box in src/gui/mainwindow.cpp; whichever feature joins second does it (FR-014)

## Dependencies

T017 before T018 to T020. T022 needs T018. T021 last. T010 is independent.

## Parallel examples

T015 beside T016. T010 beside T020.

## Implementation strategy

T017, T018, T023, T019 make every send leave a trace. T022 and T020 show it. The guide goes with them.
