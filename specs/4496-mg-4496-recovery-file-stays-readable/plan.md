# Implementation Plan: The recovery file of an unsaved song stays readable

**Branch**: `feat/mg-4496-4498-audit` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4496-mg-4496-recovery-file-stays-readable/spec.md`

## Summary

The reader takes the last 256 MiB of a larger file. The writer skips an unchanged song and cuts a file above 64 MiB down to two songs in one step. The studio names a file that gives no song and moves it aside; a file that can't be opened now, or that a newer version wrote, stays where it is, and the files beside the usual one that no running window uses are offered too.

## Technical Context

**Language/Version**: C++20; Qt 6 for the window part only

**Primary Dependencies**: none new; the existing one-step file replacement is used

**Storage**: the classic recovery file `recovery.mgj`; the form of its records is unchanged

**Testing**: CTest; unit tests on real files, window tests offscreen

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop studio and Qt-free core

**Performance Goals**: an ordinary autosave reads at most as many bytes as it would write; a cut reads the file once. A song whose text is above 24 MB is also parsed once at each save

**Constraints**: at most 256 MiB of the file in memory, as before

**Scale/Scope**: 4 source files, 2 test files, 1 page

## Constitution Check

- I, II: core stays Qt-free; nothing new to install. Pass.
- III: nothing is sent. Pass.
- IV: songs are unchanged; only older copies of the same work are dropped. Pass.
- V: each requirement has a test with a planted fault. Pass.
- VI, VII: this file is no record of runs or decisions. Pass.

After the design: no change, no violation.

## Design

- Reading: a file above the limit is read from its end; the existing search for the last whole record starts inside the first cut record and finds the next header by itself (FR-001, FR-008). The song's text gets the limits of a project
  file instead of the smaller general ones, so a song that a project file may hold comes back too.
- Writing: (1) a record above the reading limit is refused, and so is a song whose text is large enough to pass the element limit of a project file and that the parser with those limits refuses (FR-007; each element takes at least one byte and one more between two, so below 2 x 12,000,000 bytes the parse is left out); (2) if the last bytes of the file are this record, done (FR-005); (3) if the file would pass 64 MiB and holds a whole song, a new file with that song and the new
  one replaces it (FR-002, FR-003); (4) otherwise, or if the replacement fails, the record is added (FR-004).
- Start: when no song can be offered but the file has content, the window moves it aside as `recovery.unreadable-<UTC>.mgj` (a number added when that name is taken), bytes unchanged, waiting for a held file as a save does, and names it in the status line; it goes on with `recovery.mgj` (FR-006, ruling 510). Only when it can't be moved does the window use the existing "keep for later" rule, so it saves beside the file and never owns it.
- Reading the end of a file above the limit opens it after waiting for a held file, as `readLimited` does (FR-009, MG-5245). In the window that wait is 0.25 s.
- Start (second reading F1, ruling 511): each file is read once and the result kept. A song is offered. An `io.*` error (held, or no right): never moved, kept, named "can't be opened now", the window writes beside it. `schema.unknown_version` of a newer version: kept and named. `journal.empty`, `json.*` and other `schema.*`: moved aside with a rename that refuses a taken name (N2); a file gone in between is passed over silently (N1). The files `recovery-<n>.mgj` (n 2..99) that no running window uses (a list in this process and a named lock per path, held while a window uses the path) are read too; the newest song by modification time is offered and the window takes over that file; the others are named.
- The journal takes its read limits as a value (the limits of a project file in the product), so the tests can make them small.
- Import of a recovery file: above the reading limit its check sum is made piece by piece.

## Project Structure

### Documentation (this feature)

```text
specs/4496-mg-4496-recovery-file-stays-readable/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
└── checklists/requirements.md, checklists/recovery.md
```

### Source Code (repository root)

```text
include/midigenesis/core/project.h, src/core/project.cpp
src/gui/document.h, src/gui/document.cpp, src/gui/mainwindow.cpp
src/workspace/legacy_import.cpp
tests/unit/test_project.cpp, tests/gui/test_recovery_journal_kept.cpp
docs/guides/troubleshooting.md
```

**Structure Decision**: existing files only.

## Public pages

`docs/guides/troubleshooting.md` names the recovery file in two places. Both change with this feature: the unchanged song, the 64 MiB, and the file that gives no song.

## Complexity Tracking

No violation.
