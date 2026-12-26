# Implementation Plan: A damaged line in the record of paid requests is named, and nothing is sent twice because of it

**Branch**: `feat/mg-4776-call-log-damage` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4776-mg-4776-damaged-call-record/spec.md`

## Summary

One function reads a song's `calls.jsonl` and returns its records and its damaged lines with their numbers. The notice, the resend check and the choice of a new number all use it. The three appends go through MG-4774's shared step, and the resend check runs again inside the append of the resend line.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); Qt 6 only for the status line

**Primary Dependencies**: `mg_core`: `readRecordLines`, `appendRecordLine` (MG-4774); `openCallsOf`, `reopenNoticeText`, `showOpenApiCalls` (MG-4716)

**Storage**: `projects/<key>/calls.jsonl`, schema `mg.studio_api_call/1`, unchanged

**Testing**: CTest `core.api_verb_route` (scripted provider) and the Qt test `test_api_verb_route` (offscreen)

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: none; the record is read as often as before

**Constraints**: offline by default; one record lock at a time, taken inside the cost limit lock and never the other way round; nothing is held during a send; tests write only in their own folder

**Scale/Scope**: `src/ai/api_verb_route.cpp`, about 90 changed lines; one sentence in `src/gui/mainwindow.cpp`

## Constitution Check

- I Native toolchains: seam functions only. Pass.
- II Local-first, Qt-free core: no new connection; the core has no Qt. Pass.
- III Modular; recorded work is kept; no automatic resend of uncertain requests: that is the aim. Pass.
- IV MIDI: not touched. Pass.
- V Verification: each requirement has a test or a reading task; today's behaviour is planted and must go red. Pass.
- VI, VII: no musical or quality claim. Pass.

Checked again after the design: no change.

## Design by requirement

- **FR-001, FR-007** `readCalls` parses each line; a line without this schema, one of the events open, close, resend and answer (MG-4803), and a whole call number is damaged, unless FR-013 applies. A whole last line without its end counts as a record.
- **FR-002** `damagedLinesText` writes the sentences; `reopenNoticeText` uses it in place of "Some lines could not be read."
- **FR-003** `showOpenApiCalls` adds the same text to the status line, also after a count.
- **FR-004** `resendRefusal` returns `route.api.resend_record_damaged` for a damaged line after the open line, for any damaged line when no line of the call is found, and for a record that can't be read. "Used" and "not uncertain" are answered first, since they are certain.
- **FR-005** the resend line's append repeats `resendRefusal` under the record's lock; a refusal settles the reservation as not sent.
- **FR-006** all three appends use `appendRecordLine`.
- **FR-008** `nextCallNumber` also takes the numbers that damaged lines still show (`callNumberIn`). The cost limit lock, which every window takes before it chooses a number, is now let go after the open line is written, not before.
- **FR-009** it is let go before the provider is called.
- **FR-010** no door is added (SC-007, reading task). **FR-011** the texts hold a line number and a call number only (SC-005, test).
- **FR-012** nothing in the send path looks at damaged lines except for the number.
- **FR-013** `readCalls` keeps the lines of a newer version apart (a later schema number, or another event word with this schema); `newerLinesText` names them; `resendRefusal` treats them like damaged lines, with `route.api.resend_record_newer`.
- **FR-014** `nextCallNumber` returns the refusal `route.api.record_unreadable`; the text comes from `unreadableRecordText`, the title from `song.json`.
- **FR-015** `noteSongTitle`, `forgetSongTitle`; the transcript dialog's "Delete all records" calls the second one.
- **FR-016** `recordMissing` looks at the song's own journal (reserved, dispatched, uncertain, charged); `sendImpl` refuses with `route.api.record_missing` before every other step; `openCallsOf` fills `missingRecord`; an empty record is written with `platform::saveAtomic` before the first reservation, under the cost limit lock.
- `openCalls` (all songs) passes over a record that can't be read and names no damage. Only tests call it.

## Project Structure

```text
include/midigenesis/ai/api_verb_route.h     # OpenCallsRead::damagedLines, damagedLinesText, newerLines, newerLinesText
src/ai/api_verb_route.cpp                   # readCalls, callNumberIn, resendRefusal, sendImpl
src/gui/mainwindow.cpp                      # status line
tests/ai/budget/api_verb_route_check.cpp    # case damaged_record; changed notice texts
tests/gui/test_api_verb_route.cpp           # status line, kept title
tests/gui/test_mg4207_session_record.cpp    # the kept title goes with the records
tests/core_standalone/shared_log_check.cpp  # api_calls: two programs, no number twice (core.shared_log)
```

**Structure Decision**: existing files only.

## Plants

| Plant | Change back to today's behaviour | Must turn red |
|---|---|---|
| P1 | damaged lines are skipped without a word | `core.api_verb_route` (damaged_record, notice) |
| P2 | the open line is appended plainly | `core.api_verb_route` (damaged_record, fresh line) |
| P3 | no second resend check in the append | `core.api_verb_route` (damaged_record, another window) |
| P5 | a newer version's line is called damaged | `core.api_verb_route` (damaged_record, notice), `test_api_verb_route` |
| P4 | the cost limit lock is let go before the open line | `core.api_verb_route` (damaged_record, lock) |
| P6 | a record that can't be read counts as an empty one | `core.api_verb_route` (damaged_record, unreadable record) |
| P7 | a missing record counts as an empty one | `core.api_verb_route` (damaged_record, missing record) |

## Complexity Tracking

No violations.
