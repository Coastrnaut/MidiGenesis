# Implementation Plan: Studio sends leave a trace before they start

**Branch**: `feat/mg-4610-cli-intent` | **Date**: 2026-12-24, reworked 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

`CliStudioRoute` saves an intent line as its last step before Claude Code starts and names it in the call record. A Qt-free reader finds the lines without a
closing record. The studio names them at its start and at song opening. Task sends moved to MG-4789.

## Technical Context

**Language/Version**: C++20; Qt 6 in src/qt and src/gui

**Primary Dependencies**: `CliStudioRoute::send` (src/qt/cli_studio_route.cpp), `appendRecordLine` (MG-4774, include/midigenesis/core/record_append.h),
`platform::NamedProcessLock` (include/midigenesis/core/platform.h)

**Storage**: `intents.jsonl` beside `calls.jsonl` in the application data folder; only ever appended

**Testing**: QtTest with the stand-in program tests/tools/fake_claude_cli.cpp; the user path as a child process that is ended

**Target Platform**: all three

**Constraints**: the reader is Qt-free; no request text; no path from an intent to a start; tests use their own temporary folder

**Scale/Scope**: 3 hours

## Design

| Requirement | Where | Change |
|---|---|---|
| FR-010, FR-011, FR-020 | `beforeStart` in src/qt/cli_studio_route.cpp | last step, after the counter: take the lock, `appendRecordLine` of the intent line; on failure `cli.intent.write`. Only the start follows |
| FR-012, FR-019 | after the send | the record gains `intent`, and `reply_saved: false` when text came and its file is missing; also for failed and stopped sends |
| FR-013 | the record's append | its result goes into `CliSendOutcome`; the transport, which knows whether the call's line is in `studio-song`, turns it into the sentence `recordNote`, which both panels show with every status line of the result |
| FR-016 | `prepare` | an empty folder becomes `<data folder>/projects/studio-song` |
| FR-018 | `VerbTransport::setSongInMemory`, `CliSendPreview::unsavedSong` | the panels know it already (`AiVerbPanel::setSongInMemory`, `ProofEPanel::setSongInMemory`); the route then puts the line into `<data folder>/projects/studio-song` |
| FR-012, FR-014, FR-017 | new src/ai/provider/cli_intents.cpp | line format, `readCliIntents(folder, projects, seen calls left out or included)`, `markCliIntentsSeen`. "Included" is for MG-4727 |
| FR-014, FR-017 | new src/gui/cli_open_calls.cpp; `launch`, `afterSongAttached` and `openProject` in src/gui/mainwindow.cpp | text, box with "Mark as seen" and OK, status line where no question is asked |
| FR-006 | docs/guides/ai-composer.md:507, docs/guides/privacy-security.md:295 | correct the row; add `intents.jsonl` to the file table |

**Running or dead**: the route holds the lock `midigenesis-cli-intent-<id>` from before the line is written until the record is saved, inside `send()`, because a
Windows mutex belongs to its thread. A dead program frees it. No process id: ids are used again by other programs.

**Order in the reader**: read the intents, look at the locks, and only then read `calls.jsonl`. The other way round a call that ends in between looks possibly
charged. If the lock can't be created, the call counts as open.

**Record of an unsaved song**: its intent is in `studio-song`, its record in `projects/<song>`. The reader follows the id only when it is a plain folder name.

**Raw stream**: after a failed send without a kept reply, `reply_saved: false` is set when the stream file couldn't be saved and the stream held answer text.

## Constitution Check

- Durable before send, no automatic resend (Round 3 rules): strengthened. Pass.
- Mocks never count as real models: only the stand-in. Pass.
- Qt-free core: reader and line format are in src/ai without Qt. Pass.
- No request text, key or path in the line; nothing new is sent. Pass.

## Project Structure

```text
include/midigenesis/ai/cli_intents.h, src/ai/provider/cli_intents.cpp   # line format, reader, "seen"
include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp  # lock, line, record, results of the writes
src/gui/ai_verb_transport.h, cli_verb_transport.*                       # setSongInMemory, recordNote
src/gui/ai_verb_panel.cpp, src/gui/brief_editor.cpp                     # pass the flag, show the note
src/gui/cli_open_calls.*, src/gui/mainwindow.*                          # notice, button, three places
tests/qt/test_claude_cli_intent.cpp, tests/gui/test_cli_verb_intent.cpp # User Story 3
docs/guides/ai-composer.md, docs/guides/privacy-security.md             # FR-006
```

## Complexity Tracking

| Risk | Why | Mitigation |
|---|---|---|
| Two notices when MG-4716 joins | both put a box at song opening | the join puts both groups into one box; text and reader are apart from the box |
