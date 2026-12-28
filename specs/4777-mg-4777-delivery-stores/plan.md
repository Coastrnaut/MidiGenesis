# Implementation Plan: No song is lost from the catalogue when deliveries overlap or stop

**Branch**: `feat/mg-4774-4777-shared-logs` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4777-mg-4777-delivery-stores/spec.md`

## Summary

One function for the print store and one for the index lock the store, read it, check it and save it. The delivery calls them three times over: as a check before the album is touched, for the final write, and when the song is delivered again.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: `mg_core`: `recordLockName` of MG-4774, `NamedProcessLock`, `saveAtomic`, the song record's `appendEvent`

**Storage**: `index.csv`, the print store (JSON), `mg.factory.delivery/1`; formats unchanged

**Testing**: CTest `cli.factory_deliver` through the real program

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64

**Project Type**: command line

**Performance Goals**: none; a delivery reads each store twice instead of once

**Constraints**: offline; album files are write-once; one lock at a time; tests write only in their own folder

**Scale/Scope**: `src/orchestration/factory_post.cpp`, about 90 changed lines; `src/cli/factory_post_cli.cpp`, the answer

## Constitution Check

- I Native toolchains: seam functions only. Pass.
- II Local-first, Qt-free core: no connection, no Qt. Pass.
- III Modular; recorded work is kept: that is the aim. Pass.
- IV MIDI: files aren't touched. Pass.
- V Verification: each requirement has a test or a reading task; today's behaviour is planted and must go red. Pass.
- VI, VII: the row's note still says "not listened to"; no quality claim. Pass.

Checked again after the design: no change.

## Design by requirement

- **FR-001, FR-003, FR-007** `withStoreLock` waits at most 10 s for the lock named after the store (`factory.busy`). `addPrint` and `addIndexRow` read, check, add what is missing and save, all inside it. `csvHasCell` compares whole cells of the path column.
- **FR-002** the two calls follow each other; neither is made inside the other. The song record's own lock is taken after both.
- **FR-004** the same two functions with `write` false, at the place of today's checks.
- **FR-005, FR-006, FR-008** in the "same MIDI" branch of `deliverSong`: print, row, then the event when no "delivered" event of this attempt exists and a delivery record in the folder names this attempt and this MIDI file. `DeliverResult::putBack` names them; the command prints them and adds `put_back` to the JSON answer only when it isn't empty.
- **FR-011** `unfinishedVersion` reads the number from " - version N.mid" and looks for a delivery record that names the file; without one `deliverSong` goes on with this version and skips files that have the right bytes.
- **FR-009** `prepareEntries` builds print and row for both paths.
- **FR-010** no format changes.

## Project Structure

```text
include/midigenesis/orchestration/factory_post.h   # DeliverResult::putBack
src/orchestration/factory_post.cpp                 # withStoreLock, addPrint, addIndexRow, deliverSong
src/cli/factory_post_cli.cpp                       # the answer
tests/cli/factory_deliver.cmake                    # stopped delivery, only the row, damaged store, race
```

**Structure Decision**: existing files only.

## Plants

| Plant | Change back to today's behaviour | Must turn red |
|---|---|---|
| P1 | "unchanged" returns before anything is put back | `cli.factory_deliver` ("put back") |
| P3 | the path is searched as text (the code before the repair) | `cli.factory_deliver` ("two albums") |
| P4 | only the lock is taken away | `cli.factory_deliver` ("lock index 014") |
| P2 | no lock; 300 ms between reading and saving, so that the overlap is certain | `cli.factory_deliver` ("race") |
| P5 | a version without its record counts as delivered (the code before the repair) | `cli.factory_deliver` ("stopped version 2") |

## Complexity Tracking

No violations.
