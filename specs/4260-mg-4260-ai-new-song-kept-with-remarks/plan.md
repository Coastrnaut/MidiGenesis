# Implementation Plan: An AI's new song with only remarks is kept, and a paid answer is never lost (MG-4260)

**Branch**: `feat/mg-4260-ai-new-song-with-warnings` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4260-mg-4260-ai-new-song-kept-with-remarks/spec.md`

## Summary

The reply check separates errors from other remarks. Only errors refuse; the others go to a new list that the preview shows. The panel gets
an answer box: it holds the answer as it came, says where it is stored, saves it on request, and asks before a paid answer is dropped. The
Claude Code route passes on the file it already writes. The API route passes on the number of the row in the song's record (MG-4207).

## Technical Context

**Language/Version**: C++20, CMake; Qt 6 Widgets for the panel, the new-song window and the main window

**Primary Dependencies**: none new

**Storage**: a text file only where the person chooses; the song's existing encrypted transcripts and audit rows (tables unchanged)

**Testing**: CTest programs that exist: `core/test_ai_verbs.cpp`, `gui/test_ai_verbs_gui.cpp`, `gui/test_api_verb_route.cpp`,
`gui/test_simple_mode.cpp`; Qt tests run offscreen

**Target Platform**: Windows x64 (runs of record), Linux x64, macOS arm64

**Project Type**: desktop app with command line and MCP server over one core library

**Performance Goals**: the check builds a song once more, a few milliseconds beside a call of many seconds

**Constraints**: `mg_core` stays free of Qt; request text, consent and cost limits unchanged; no test contacts an AI

**Scale/Scope**: answers up to the request's token limit; an encrypted transcript holds at most 1 MiB (present limit)

## Constitution Check

*GATE: passed before Phase 0 and again after Phase 1.*

- Native C++ core without Qt: the check and the transcript helper are in `mg_core`; only windows are in the studio. Pass.
- Offline by default, no silent sending: nothing here sends, resends or changes consent. Pass.
- Privacy: an API answer is stored only by the person's Save, or encrypted when the song's transcripts are on. The portable archive leaves
  transcripts out, as before. Pass.
- One durable song: Apply still goes through the workspace service. The staging song of the new-song window stays in memory. Pass.
- No invented music or real names: test songs are made up. Pass.

## Design

1. **Reply check** (`verbs.h`, `verb_reply.cpp`): `VerbCheck::warnings`. For a new song, the check reads the findings of the built chart:
   errors go to `diagnostics`, the rest to `warnings`, both as `Diagnostic::text()`. `canApply()` stays as it is.
2. **New findings of an edit**: compared by code, message and excerpt, and counted, not by position. For remarks of a section edit the
   baseline is the chart with the same pattern copies but without the reply's rows, so a copied old remark isn't new. For errors the
   baseline is the chart of the request, so nothing that was refused for an error passes now.
3. **Cut-off song** (`holdsChartText`): a line that starts with `SONG ` makes the text a song (a single pattern doesn't). A new song like that without its
   markers and without the end line is now read, and refused as cut off. A paid "decline" is asked about in any case (design point 12).
4. **Preview** (`ai_verb_preview.*`): lists `warnings` right after the headline for an answer that can be applied, and after the errors for a refused
   one. `showRefused(reason)` shows a refusal without a checked reply. Without remarks the text is the same as before.
5. **Answer box** (new `src/gui/ai_answer_box.h/.cpp`): the text in a read-only field, the line that says where it is stored, the button
   "Save the answer as a file...", and `mayDrop(leaving)`. State and rules: [data-model.md](data-model.md). The save dialog and the question
   can be replaced in tests.
6. **Panel** (`ai_verb_panel.*`): gives every answer to the box. Cancel, Send, and a Prepare that drops a usable result call `mayDrop` first. After any refusal, also a
   refused Apply, the box opens the text. A change of the kind of request or of the selection doesn't clear the box.
7. **New-song window**: `reject()` asks `mayLoseReply()`; the Close button, Escape and the window's X all come through it. If the song can't
   be stored after Apply, the window gives the answer back to the panel as not applied. A second Create on the main page asks before it
   replaces the sentence.
8. **Main window**: `closeEvent` asks every AI panel first, before anything is saved or stopped.
9. **Transports**: `VerbSendResult::replyFile` of MG-3939 (Claude Code: the reply file the route wrote, also after a failed or cancelled call) and
   `VerbSendResult::recordedExchange` (API: the row of this call in the song's record). `ApiVerbRoute` passes on text that arrived with a
   failure or before a cancel.
10. **Encrypted copy**: written by the chain of the studio's connection (MG-4207), nowhere else. The panel looks in the song's transcripts for
    the row of this call and says whether a copy is there. The transcripts in the AI settings aren't encrypted and aren't used.
11. **Announcement of a copy in the open song** (`copy_notice.*`): a small line between the request text and Send, in the verbs part and in the
    brief part. It speaks of the panel's own song unless the window names another one, as the new-song window does. It asks the transport
    whether its connection has the record layer, then the open song's transcript setting, then the computer's cipher: the three conditions of
    the writer in `MainWindow::applySessionRecord`. `StudioAiConnection` remembers the open song a session was built for; with another song
    the session is replaced (`ApiVerbRoute::refuseNewSends`, which doesn't cancel a running send).
12. **One rule for dropping** (`AiAnswerBox::mayDrop`): paid and not safe means a question, whatever the answer is for. The new-song window
    tells the panel that its song is only in memory, so nothing in it is safe before it has a folder.
13. **Closing while a paid request runs**: `AiVerbPanel::mayLoseReply` asks first. "Stop" cancels the request and answers "not now"; when the
    request has ended the panel signals `readyToClose`, and the window that wanted to close tries again. Nobody waits for the call in the
    window's thread, because the brief part's own waiting loop may be below on the stack.
14. **Brief part**: a box for each answer (`addBoxes`), hidden while a file holds it. `orch::sentence::Run` tells whether the draft line holds
    the song and whether its record holds the brief; neither goes into the run's recorded form. The alternative, a draft line only on the
    person's word, would need a repair and a send record without a line in the song.
15. **New-song window**: one signal `resultApplied` for every Apply in the panel; the window stores a chart song as before and any other song
    as it stands. It writes the brief to the new song's record (`recordBrief`).
16. **Claude Code, stopped but whole**: `CliSendOutcome::keptReply` carries the text to the window only.
17. **One request at a time** (FR-030): `AiVerbPanel::resetRun`, the only place that empties the request, returns while `busy()`; the list is
    off; `AiNewSongWindow::prepareCreate` and the Create handler in `studio_shell.cpp` return the panel's `busyText()`.
18. **A brief part's song that is gone** (FR-031): `ProofEPanel::songGone()` takes the mark "applied" from the boxes. It is called after a stale
    Apply, after a failed store, and wherever a new run or an offline song takes the place of the old one.
19. **Changed settings** (FR-032): `StudioAiConnection::leaveVerbApiRoute` uses `refuseNewSends` where `retire` stood and remembers the session
    (weakly) with its address. `stopForbiddenVerbApiSends` retires the remembered ones when the stored choice is Offline or
    `evaluateEndpoint` refuses that address. A withdrawn consent is stopped by the chain's own consent gate, as before. The compose chain
    keeps the rule of MG-4071. The panels are told, and speak only while their transport is `replaced()`.
20. **Broken stream** (FR-033): `MessageStreamAccumulator::arrivedText()` goes into `refusedText` (point 9 and FR-025), also when the transport
    failed; `AuditTranscript::partText` carries it, redacted, to the encrypted copy and is neither serialised nor replayed.
21. **Who writes to the encrypted transcripts** (FR-020): `ws::keepExchangeTranscript`, called for each exchange of a chain that
    `MainWindow::applySpendSafety` built. The Claude API route of the panel is `StudioAiConnection::route`, entry `StudioVerbApi`; the panel
    gets the row as `recordedExchange`.
22. **Guide**: `docs/guides/` gets a short part on what happens to an answer on each route.

## Project Structure

```text
include/midigenesis/ai/verbs.h                 warnings, holdsChartText
src/ai/verb_reply.cpp                          check
include/midigenesis/ai/api_verb_route.h        text of a failed call and the row's number passed on
src/ai/api_verb_route.cpp
src/gui/ai_answer_box.h, .cpp                  new
src/gui/ai_verb_preview.*, ai_verb_panel.*, ai_verb_transport.h
src/gui/api_verb_transport.cpp, cli_verb_transport.cpp
src/gui/ai_new_song_window.*, mainwindow.cpp
src/gui/brief_editor.*                         the brief part
include/midigenesis/orchestration/sentence_song.h, src/orchestration/sentence_song.cpp
include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp
src/gui/ai_connection.*, studio_shell.cpp        running requests
src/ai/provider/stream.cpp, resilience.cpp, src/ai/consent/audit.cpp, src/qt/claude.cpp   the part of a broken stream
tests/core/test_ai_verbs.cpp, tests/gui/test_ai_verbs_gui.cpp, test_api_verb_route.cpp, test_simple_mode.cpp
```

**Structure Decision**: one new widget file; everything else goes into files that exist. No new test program, so no new registration.

## Complexity Tracking

None.
