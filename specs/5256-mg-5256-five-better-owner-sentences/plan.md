# Implementation Plan: Five better sentences of the owner's texts

**Branch**: `feat/mg-5256-better-sentences` | **Date**: 2026-12-27 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5256-mg-5256-five-better-owner-sentences/spec.md`

## Summary

Five texts are replaced where they are made. Two of them lose the frame that the window puts around a reason, because the approved words cover the whole line.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the window parts

**Primary Dependencies**: none new

**Storage**: no new field; the codes in the song's record stay

**Testing**: CTest: `test_proof_e_gui`, `test_verb_reply_kept`, `test_mg4805_last_look`, `test_mg4806_ai_plan_in_history`, `core.composer_history_standalone`, the core tests of the sentence flow and of the budget

**Target Platform**: Windows x64 of record; Linux and macOS build the same code

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: none

**Constraints**: scripted providers only; no outbound connection

**Scale/Scope**: seven source files, one line to twenty in each

## Constitution Check

| Principle | Result |
|---|---|
| II Offline core | The sentences for the record of a send are made in Qt-free code; the window shows them |
| III Safe integrations | Nothing changes in sending, booking, consent or open sends |
| V Proportionate checks | One whole-text check for each sentence, seen red with the old words |
| VII Privacy | No text holds song content, a key or a path |

After design: no violation.

## Design

| Entry | Place | Change |
|---|---|---|
| 11 | `src/composer/prompt_history.cpp` (`saveForDispatchAndRecord`), `src/gui/ai_song_flow.cpp` (`askForPlan`) | With the code `composer.history.full` the reason is the approved text after "Nothing was asked. ", with the number of entries; the page puts a full stop instead of a colon. Every other reason stays |
| 14 | `src/orchestration/sentence_song.cpp` | The message of `proof_e.send_cancelled` when the request had left |
| 14, 15 | `src/gui/brief_editor.cpp` (`confirmSend`) | These two reasons stand alone; every other one keeps its frame |
| 14 with a call number | `src/gui/brief_editor.cpp` (`noteUnusedReplies`) | The sentence about the charge is left out, because the call's note says it |
| 17 | `src/orchestration/sentence_song.cpp` (`closedSendsText`), `src/gui/brief_editor.cpp` (`closeOpenSends`) | One function makes the text from the number of closed sends and how many of them had left |
| 31 | `src/ai/keys/budget.cpp`, `src/ai/provider/batch_send.cpp` | One word |

`recordPrompt` keeps its own message, because the other callers start something else ("Nothing was started.").

## Project Structure

```text
src/composer/prompt_history.cpp
include/midigenesis/orchestration/sentence_song.h, src/orchestration/sentence_song.cpp
src/gui/ai_song_flow.cpp, src/gui/brief_editor.cpp
src/ai/keys/budget.cpp, src/ai/provider/batch_send.cpp
tests/core, tests/core_standalone, tests/gui       (extended)
specs/4784-*, specs/4805-*, specs/4806-*, specs/4969-*  (their contracts/texts)
```

**Structure Decision**: each text stays where it is made today.

## Complexity Tracking

No violation.
