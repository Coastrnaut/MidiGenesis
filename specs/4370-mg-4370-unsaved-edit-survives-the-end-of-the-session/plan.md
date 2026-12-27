# Implementation Plan: An edit that could not be saved survives the end of the session (MG-4370)

**Branch**: `fix/mg-4370-4430-lost-edits` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

While edits are unsaved, the studio writes them into one small file of the song's folder (or of its own data folder). The file goes away
when the edits are stored or taken out. At the end of the Windows session the shutdown sequence writes it before it records the close. Every
writable opening reads these files, and the window offers each one: put back, save as a file, keep, discard.

## Technical Context

**Language/Version**: C++20 (MSVC, Clang, GCC); Qt 6 only in `src/gui`

**Primary Dependencies**: none new

**Storage**: `<song folder>/kept-edits/<id>.json`, or `<studio data folder>/kept-edits/<id>.json`; [data-model.md](data-model.md)

**Testing**: one core check program (no Qt) and one studio test program (offscreen), both through CTest

**Target Platform**: Windows (of record), Linux, macOS

**Project Type**: desktop application with a core library

**Performance Goals**: at most one writing per 250 ms while edits are unsaved; none otherwise

**Constraints**: the core stays free of Qt; nothing is sent; no question at the end of the session

**Scale/Scope**: one new core file pair, changes in 5 files, 3 guide pages

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | The file code uses the platform seam (`writeTextAtomic`, `readText`); no platform macro |
| II Offline, deterministic core | `kept_edits` is in mg_core, no Qt, no network; no music is generated |
| III Safe integrations | no provider is touched |
| IV Verified MIDI | locks hold: putting back goes through the same check and store as every edit |
| V Honest verification | red before the repair and one planted fault per rule; what has not run is said |
| VI No unsupported claims | the two known limits stand in the spec and the guide |
| VII Privacy | the file holds music and edit names, no path, key or request; the privacy page names the place |
| Studio 2.0: one transaction path | putting back uses the workspace service; the kept file is no second master: it is only offered |

No violation. Checked again after Phase 1: the same.

## Project Structure

```text
include/midigenesis/workspace/kept_edits.h   new: KeptEdit, write, read, remove
src/workspace/kept_edits.cpp                 new
include/midigenesis/workspace/autosave.h     pendingLabels(), keptReason()
src/workspace/autosave.cpp
include/midigenesis/workspace/shutdown.h     ShutdownInputs::keepUnsaved, ShutdownReport::editsKept
src/workspace/shutdown.cpp
src/gui/document.h, document.cpp             writes and removes the file; reads it when opening; puts edits back
src/gui/recovery_prompt.h, recovery_prompt.cpp   the offer's question
src/gui/mainwindow.h, mainwindow.cpp         asks after every opening; the session end; "Close anyway" deletes
tests/core_standalone/mg4370_kept_edits_check.cpp   new
tests/gui/test_mg4370_unsaved_edit_survives.cpp     new
tests/workspace_saving.cmake, tests/qt/CMakeLists.txt
docs/guides/professional.md, troubleshooting.md, privacy-security.md
```

**Structure Decision**: the record and the close rule are in the core, so a check without Qt proves them. The studio only decides when to
write and asks the person.

## Order of work

1. Core file and its check. 2. Shutdown rule and its check. 3. Document. 4. Window. 5. Studio tests. 6. Guides. 7. Planted faults as patches.

## Complexity Tracking

None.
