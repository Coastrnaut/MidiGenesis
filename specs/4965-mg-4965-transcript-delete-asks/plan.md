# Implementation Plan: Deleting transcripts asks first

**Branch**: `feat/mg-4965-4362-ask-and-say` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4965-mg-4965-transcript-delete-asks/spec.md`

## Summary

Both buttons use the question that the provider studio already asks before a lower retention time deletes files (title "Delete transcripts", No preset). The
numbers come from the store's own dry count, which applies the same rules as the deletion. After a Yes the count is taken again; when it differs, the question comes again.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: Qt 6 Widgets and Test; nothing new

**Storage**: the transcript folder's JSON files and the settings file, formats unchanged

**Testing**: Qt Test offscreen, in a fresh temporary folder

**Untested, never opened by a test**: the places that open the computer's real key store: `ConnectClaudeDialog::forStudio`, the "Claude keys..." button
(`src/gui/provider_studio.cpp:219`) and the check of the local connection (`src/gui/ai_connection_wiring.cpp:134`)

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: desktop app

**Performance Goals**: one more read of the transcript folder per press (it is read once an hour today)

**Constraints**: offline; nothing is sent; no key store

**Scale/Scope**: one source file, one header comment, one new test file, two existing tests that now answer the question

## Constitution Check

| Principle | Result |
|-----------|--------|
| I Native toolchains | Pass: no platform code |
| II Local-first | Pass: local files only; `mg_core` untouched |
| III Modular | Pass: the window asks, the store counts and deletes |
| IV MIDI correctness | Not touched |
| V Honest verification | Pass: real question box, offscreen; a planted fault per rule |
| VI Honest quality | Pass: the question's numbers are the store's |
| VII Privacy | Pass: the question names the folder, numbers and dates, no text of a transcript |

After the design: unchanged, no violation.

## Project Structure

### Documentation (this feature)

```text
specs/4965-mg-4965-transcript-delete-asks/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/question.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/provider_studio.cpp, provider_studio.h    # the question before both deletions
tests/gui/test_mg4965_transcripts_ask_first.cpp   # new
tests/gui/test_provider_studio.cpp                # two tests delete through the question
tests/qt/CMakeLists.txt                           # the new test's names
```

**Structure Decision**: the question sits in the two methods, not in the buttons' connections, so that no other caller can delete without it.
