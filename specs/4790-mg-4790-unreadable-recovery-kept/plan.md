# Implementation Plan: A recovery file the studio cannot read is kept and named

> Written for the first design. MG-4496 and MG-4877 on main deliver it in another form: see "State on main" in [spec.md](spec.md). Only the test
> `unreadableFileSurvivesSaveAndClose` in tests/gui/test_recovery_journal_kept.cpp comes from this feature.

**Branch**: `feat/mg-4790-unreadable-files-kept-2` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4790-mg-4790-unreadable-recovery-kept/spec.md`

## Summary

MG-4877 finds the recovery files that no window uses and lists those that can't be read. This feature adds one step after it: each listed
file is held, looked at again and renamed beside itself, and one message says for each file what is wrong, what it is called now and what
the person can do. A file that only can't be opened keeps its name.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: mg_core: `HeldJournal`, `waitingJournals` (MG-4877) and `platform::placeNewFile` (MG-1282); Qt 6 Widgets for the message

**Storage**: recovery files, format unchanged; new name `recovery-unreadable-N.mgj`

**Testing**: CTest `core.recovery_journals`; QtTest offscreen `test_mg4790_unreadable_recovery_kept`, `test_mg4877_window_journals`

**Target Platform**: Windows x64; Linux and macOS as development platforms (no platform code)

**Project Type**: desktop application

**Performance Goals**: a second reading only of a file that couldn't be read, at the start; nothing extra for readable files or autosaves

**Constraints**: mg_core stays Qt-free; at most 256 MB of a file are read (MG-4877)

**Scale/Scope**: 1 core file, 1 studio file, 2 new small studio files, 1 new test, 2 tests extended

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Result |
|---|---|
| I. Native toolchains | Pass: no platform code |
| II. Local-first, deterministic core | Pass: the renaming is in mg_core, without Qt |
| III. Modular engines, safe integrations | Pass: nothing is sent |
| IV. Verified MIDI correctness | Pass: no musical data is changed |
| V. Proportionate, honest verification | Pass: 8 plants, one for each guarded rule |
| VI. No unsupported claims | Pass: the limits are named in the spec |
| VII. Privacy | Pass: the message names a path on this computer; nothing is logged |

After design: unchanged, no violation.

## Project Structure

### Documentation (this feature)

```text
specs/4790-mg-4790-unreadable-recovery-kept/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/unreadable-recovery-file.md
└── checklists/requirements.md, kept-files.md
```

### Source Code (repository root)

```text
include/midigenesis/core/recovery_journals.h, src/core/recovery_journals.cpp   setAsideUnreadable, cannotBeOpened
src/gui/unreadable_journal.h, src/gui/unreadable_journal.cpp                   the text for the person
src/gui/mainwindow.cpp                                                         checkRecovery: rename, then tell
docs/guides/troubleshooting.md                                                 the new name, in both places
tests/core_standalone/recovery_journals_check.cpp                              the renaming
tests/gui/test_mg4790_unreadable_recovery_kept.cpp                             start, work, save, close, kill; found by the file pattern
tests/gui/test_mg4877_window_journals.cpp                                      its unreadable file now has a new name
```

**Structure Decision**: the renaming stands beside the code that holds and reads the files, because only there it is known that no other
window uses the file.

## Complexity Tracking

No violation to justify.
