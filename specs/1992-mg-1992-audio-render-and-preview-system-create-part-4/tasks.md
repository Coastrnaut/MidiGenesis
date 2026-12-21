# Tasks: Tracks on one MIDI channel each keep their own sound (MG-1992)

**Input**: Design documents from `specs/1992-mg-1992-audio-render-and-preview-system-create-part-4/`

**Tests**: requested by the ledger acceptance; each story writes its test first.

## Phase 1: Setup

(none)

## Phase 2: Foundational

- [X] T001 Record program, bank and note-start calls in one ordered list in tests/core_standalone/fluid_mock.h, beside the existing records

## Phase 3: User Story 1 - every part is heard with its own instrument (P1)

**Goal**: each note starts with its own part's program. **Independent test**: `audio.shared_channel_programs`.

- [X] T002 [US1] Write tests/core_standalone/shared_channel_programs_check.cpp: piano and violin on one channel (alternating and overlapping), a program change inside one part also at the tick of a note, two drum kits, a silent and a muted part with another program, equal programs that stay together; follow every note to the program active on its channel; built-in set: mix equals the sum of the parts with the limiter off
- [X] T003 [US1] Register `audio.shared_channel_programs` in tests/fluidsynth/CMakeLists.txt
- [X] T004 [US1] Repair src/export/fluidsynth.cpp or src/export/audio.cpp where the check finds a wrong note; if it finds none, say so in research.md

## Phase 4: Polish

- [X] T005 Build, run `^(audio\.shared_channel_programs|core\.fluidsynth_standalone|core\.soundfont_record|test_fluidsynth)`, and record the fail check (parts share the channel again in src/export/fluidsynth.cpp) in quickstart.md

## Dependencies

T001, T002, T003, T004, T005 in this order. MVP: user story 1.
