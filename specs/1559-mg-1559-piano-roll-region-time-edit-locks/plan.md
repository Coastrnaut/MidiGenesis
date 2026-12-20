# Implementation Plan: Time locks and edit locks on piano roll regions

**Branch**: `feat/g-pianoroll` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

The MG-443 region lock gains an optional `aspect`: `all` (default, today's lock, stored without the field so existing
songs keep their bytes), `time` or `edit`. Time and edit locks protect notes only. The shared region check
(`regionMaterialChanged`, used by `orch::lockViolations` and therefore by every versioned path, the studio document and
the Song Workspace Service) compares, for a time lock, each protected note's track, id, start and length; for an edit
lock, the pitch, velocity, articulation and motif of every note that sounds in the range before or after, looked up by
id. Refusal text names the kind. The region lock panel gets a "Protects" choice; `arrange::RegionLockRequest` carries it.

## Technical Context

**Language/Version**: C++20 (core, arrange); Qt 6 Widgets (panel)

**Primary Dependencies**: none new

**Storage**: the song's `locks.regions` metadata (MG-443 JSON); one optional field `aspect`

**Testing**: CTest `backlog.cap_0192.ac06_time_and_edit_locks` (Qt-free check through the piano roll edit path and the
shared lock check), `core.region_locks` (existing, unchanged bytes), the panel suite `test_region_lock_panel`

**Target Platform**: all; Windows x64 record

**Project Type**: desktop application with Qt-free core

**Performance Goals**: the edit-lock comparison is linear in the notes of the covered tracks, like today's check

**Constraints**: no change to the Song Workspace Service API or its contracts; mg_core Qt-free; existing locks identical

**Scale/Scope**: up to 256 region locks per song (unchanged)

## Constitution Check

- I (Qt-free core): the model and check stay in mg_core. Pass.
- II (deterministic): same songs, same answer. Pass.
- III (modules): the shared check is reused; no new enforcement path. Pass.
- IV (MIDI correctness): locks never change notes; stored bytes of existing locks unchanged (planted check). Pass.
- V (verification): acceptance check plus existing region-lock check and panel suite. Pass.
- VI (honest claims): other paths treat time/edit locks as full note locks (stricter) and say so. Pass.
- VII (privacy/licence): reason text is the person's own; nothing sent. Pass.
- Studio 2.0 (locks, transactional changes, only the person changes locks): unchanged. Pass.

Re-checked after design: no violation.

## Project Structure

### Documentation (this feature)

```text
specs/1559-mg-1559-piano-roll-region-time-edit-locks/ plan.md research.md data-model.md quickstart.md contracts/ checklists/ tasks.md
```

### Source Code

```text
include/midigenesis/core/region_locks.h, src/core/region_locks.cpp      # aspect field, check, refusal text
include/midigenesis/arrange/region_locks.h, src/arrange/region_locks.cpp # request field, list text
src/gui/region_lock_panel.h/.cpp                                         # "Protects" choice
tests/core_standalone/region_lock_aspects_check.cpp, tests/arrangement.cmake  # acceptance check
tests/gui/test_region_lock_panel.cpp                                     # panel choice
```

**Structure Decision**: extend MG-443 in place; new check file for the acceptance test.

## Complexity Tracking

None.
