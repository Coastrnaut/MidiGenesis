# Implementation Plan: A brief that the person cleaned is clean in every text of the writer request

**Branch**: `feat/mg-5360-clean-brief-intent` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: `specs/5360-mg-5360-clean-brief-every-text/spec.md`; builds on MG-3450 (`contracts/brief-personal.md` there).

## Summary

Two functions in the core look at a whole brief: `reviewBrief` finds the details of every free text once, `cleanBrief` replaces them everywhere. The
Write step of the Brief window asks with the first and cleans with the second. `prepareWrite` puts the first into the prepared send, so the
existing guard refuses what nobody reviewed.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets in the window part only.
**Primary Dependencies**: none new.
**Storage**: none. The step row keeps its counts.
**Testing**: CTest `core.brief_personal` and `test_brief_personal_gui`, recording stand-ins only.
**Target Platform**: Windows x64 of record; Linux and macOS through the same code.
**Project Type**: desktop application with a Qt-free core.
**Performance Goals**: none; a brief is a few kilobytes.
**Constraints**: a clean brief's request stays byte for byte; the question's words stay; no words in logs.
**Scale/Scope**: 5 source files, about 120 lines; tests about 130 lines.

## Constitution Check

| Principle | Check |
|---|---|
| I. Native toolchains | C++ only. Pass. |
| II. Local-first, Qt-free core | the two functions are in `mg_core`, no network. Pass. |
| III. Safe optional integrations | less leaves the computer; nothing is resent. Pass. |
| IV. MIDI correctness | not touched. Pass. |
| V. Proportionate verification | the two existing tests are extended, red first. Pass. |
| VI. Honest claims | Sanitise does what the question says; the limits of the check stay named. Pass. |
| VII. Privacy | counts only in records and status. W1 and W2 wait on the owner's word list. Pass. |

Checked again after the design below: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/5360-mg-5360-clean-brief-every-text/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/brief-review.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/brief.h, src/ai/brief.cpp                          # localIntent: the one line that copies the sentence
include/midigenesis/ai/brief_personal.h, src/ai/consent/brief_personal.cpp # Finding::field, reviewBrief, cleanBrief
include/midigenesis/orchestration/sentence_song.h, src/orchestration/sentence_song.cpp # prepareWrite uses reviewBrief
src/gui/brief_editor.h, src/gui/brief_editor.cpp                          # Write asks for the whole brief; W1, W2; the AI brief step cleans repeats
tests/ai/brief_personal_check.cpp, tests/gui/test_brief_personal_gui.cpp
```

**Structure Decision**: the code of MG-3450 is extended where it stands; no new file.

## Design

1. **Free texts.** One list in `brief_personal.cpp` walks the brief: `sentence`, `intent`, `tuning`, `feel`, `sections` (each name), `lanes` (each role), `parent`
   when it isn't 64 lower-case hex digits. `reviewBrief` and `cleanBrief` both use it, so neither can miss a text the other sees. The other texts
   (profile, key, kit, checks, locks, lane ids, articulations) must be the profile's own before `readyToWrite` lets Write go on, and open rows make it refuse.
2. **The copied intent.** `localIntent(profile, sentence)` is the line of `fillFromProfile`. When the brief's intent equals it, the intent is a part of the
   sentence: `reviewBrief` doesn't scan it (a cut in the middle of a detail could hide or invent one), and `cleanBrief` makes it again from the
   cleaned sentence. Any other intent is scanned and cleaned like the rest.
3. **reviewBrief.** The findings of the sentence come first, exactly those of `scan(sentence)`. A finding of another text is added when its words don't stand
   as whole words inside the words of a finding that is already listed. It carries the text's name in `field`; the sentence's findings have none.
   Nothing added: the checksum is the sentence's, so a Keep of the sentence covers the Write, and rows and requests stay as today. Something
   added: the checksum is that of all free texts with their names and lengths, so a Keep covers exactly this brief.
4. **cleanBrief.** Each text is cleaned by its own scan. Then every found piece of words, longest first, is replaced where it stands as whole words in any of the
   texts, with the suggestion of its kind; of a name with two words also each word of three or more letters. A letter, a digit and a byte above 127 belong
   to a word; an apostrophe and a hyphen end it ("Maren's"). Placeholders are never searched: a replaced span is skipped. The intent is cut to
   `kMaxIntentChars` at a whole character.
5. **Send guard.** `prepareWrite` sets `p.personal = reviewBrief(approved)`. `sendOnce` and `sendBrief` stay as they are.
6. **Window.** `reviewPersonal` takes the review instead of the sentence and returns the choice only; its two callers clean: `prepareAiBrief` with
   `cleanSentence` (the sentence's own scan and the repeats of Design 4), `write` with `cleanBrief`, then `setBrief`.
   Edit: with a finding in the sentence as today; else W1 with the focus on the section names when every finding has `field == "sections"`, else W2 with
   the focus on the sentence.
7. **sanitise** skips findings with a `field`: their places belong to another text.

## Plants (patches only, in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-5360/`, run only after the owner's own yes)

- P1: `cleanBrief` doesn't make the copied intent again from the cleaned sentence → the core case with the detail across the cut red.
- P2: the list of free texts misses the section names → the section case red in both tests.
- P3: `prepareWrite` scans the sentence only → the guard case red.
- P4: the checksum is always the sentence's → "a Keep of the sentence doesn't cover a new detail" red.
- P5: the AI brief step uses `sanitise` again → `sanitiseAtTheAiBriefTakesRepeats` red.

## Complexity Tracking

No violation.
