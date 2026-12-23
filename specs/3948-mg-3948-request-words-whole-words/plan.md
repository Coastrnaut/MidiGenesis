# Implementation Plan: MG-3948 Request words are read as whole words

**Branch**: `feat/mg-3948-3953-prompt-words` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The prompt compiler gets one more argument, the reading of the request. Its default is the reading before this change, so every caller that
replays stored work is untouched. The entry points of new requests ask for the newest reading. A stored brief carries an optional mark.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_core ai (prompt compiler, read-back), composer (brief), orchestration (offline plan),
CLI, Qt studio (brief panel, wizard) | **Storage**: optional `reading` in `mg.composer.brief/1` | **Testing**: core check
`prompt_words_check`, existing prompt, brief and CLI tests | **Target Platform**: Windows x64 of record, Linux and macOS |
**Constraints**: Qt-free core; offline; stored requests byte-identical | **Scope**: about 200 lines

## Constitution Check

- Qt-free core: the reading is in mg_core; the studio only sets the mark. PASS.
- Offline default: no provider call is added or changed. PASS.
- Fixture preservation: the default reading is the earlier one; the mark is written only when the readings differ. PASS.
- Interfaces: one optional brief field, one note line, one JSON field; no new command or schema id. PASS.
- No new Python and no new dependency. PASS.

Checked again after the design below: unchanged.

## Project Structure

```text
include/midigenesis/ai/ai.h              RequestReading, compilePrompt's fourth argument, compileNewPrompt, wordsReadInside
src/ai/ai.cpp                            whole-word matching; unsupported words, planWithFallback use the newest reading
src/ai/brief_readback.cpp                newest reading; the words listed come from the compiler's own matcher
src/ai/provider/structured.cpp           the offline plan after a failed provider plan
src/shell/simple.cpp, src/gui/panels.cpp simple window, wizard
src/cli/main.cpp                         generate --prompt
include/midigenesis/composer/brief.h, src/composer/brief.cpp   SongBrief::reading, markNewBrief, readingNote
src/cli/brief_options.cpp                names every brief field
src/cli_ws/ws_cli.cpp                    compose --brief: text is new, a file is read by its mark; the note
include/midigenesis/orchestration/{plan_editing,lead_composer}.h, llm_song_plan.cpp, lead_composer.cpp   mood of the offline plan
src/gui/brief_panel.cpp                  marks a new or changed text
tests/core_standalone/prompt_words_check.cpp   the four acceptance checks and their planted faults
docs/cli/README.md                       the mark and the note
```

Not changed on purpose: the comparative benchmark, the lab arms, the brief parser of the adherence check, the engine list for a model.

## Complexity Tracking

None.
