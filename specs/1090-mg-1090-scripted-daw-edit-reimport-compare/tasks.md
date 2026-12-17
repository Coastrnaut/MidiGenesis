---
description: "Tasks for MG-1090 scripted DAW edit and reimport compare"
---

# Tasks: Scripted DAW edit and reimport compare

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/edit-delta.md, quickstart.md
**Tests**: requested (FR-008). Part A (T001-T008) is host-free and implemented in this feature. Part B (T009-T012) is the
owner host step: it stays open until the owner's REAPER install (lead brief), and nothing in it is claimed as run.

## Phase 1: Setup

- [X] T001 Write `tests/daw/fixtures/delta/after.json`: a copy of `tests/daw/fixtures/odd_meter_schema2/reports/odd_meter.json` with Keys note 0 (start 0, pitch 60) at pitch 61 and `reaper_version` naming it a hand-made edited fixture (no host run); no 64-hex literals

## Phase 2: Foundational

- [X] T002 Write `tests/daw/delta_planted.txt` (`name|before|edit|old|new|fragment`, no `[` or `]`, `<NL>` token) with other_note_changed, note_lost, edit_missing, wrong_amount (edit `Keys:0:pitch:+1`, before = MG-1088 report) and reimport_loss (edit `none`, before = after.json)
- [X] T003 Write the driver `tests/daw/EditDelta.cmake` (cmake_minimum_required 3.25): agree runs (before/after with `Keys:0:pitch:+1`; after/after with `none`), usage runs (`Keys:99:pitch:+1`, `Nope:0:pitch:+1`, `Keys:0:pitch:+200`, `Keys:0:size:+1` exit 2), each planted row exit 1 with `edit DIFFER` and its fragment; print `edit delta: OK (2 agree + 5 planted + usage)`
- [X] T004 Register `mg_oracle_daw_delta` (mg_add_oracle_target; sources `tests/daw/delta_check.cpp`, `tests/oracles/metric_family/json.cpp`) and CTest `daw.edit_delta` (TIMEOUT 120, LABELS daw) in `tests/daw/CMakeLists.txt`

## Phase 3: User Story 1 - only the intended edit changed (P1) MVP

- [X] T005 [US1] In `tests/daw/delta_check.cpp`: argument and EDIT parsing from the right (`TRACK:INDEX:FIELD:AMOUNT` or `none`, FIELD pitch|velocity|start|end), schema 2 refusal, note extraction with the MG-1088 tick rule (`--ppq N`, default 480, 1e-6 QN), sort order (start, pitch, end, velocity, channel), edit application with range checks (pitch/velocity 0..127, end after start; exit 2)
- [X] T006 [US1] Multiset comparison per track with `TRACK: expected note missing in after:` / `TRACK: after note not expected:` lines, `expected edit not found: TRACK note I FIELD old -> new`, marker, track-name and per-track `event_list` comparison (kind, channel, number, position tick, value as a sorted multiset), output and exit per contracts/edit-delta.md

## Phase 4: User Story 2 - reimport matches the edited song (P2)

- [X] T007 [US2] `none` mode path in `tests/daw/delta_check.cpp` covered by the reimport_loss row and the after/after agree run in `tests/daw/EditDelta.cmake`

## Phase 5: Polish (Part A)

- [X] T008 Build through the build token; run `^daw\.` and `^(governance|docs)\.` through the test token; record results in quickstart.md

## Phase 6: User Story 3 - owner host roundtrip (P3, owner step, open)

- [ ] T009 [US3] Edit mode in `tools/daw/reaper_import_check.lua`: with `MG_REAPER_EDIT`, write the before report, pick note 0 of the first track with notes (sorted as T005), `MIDI_SetNote` pitch +1 (−1 at 127) with noSort, `MIDI_Sort`, write the after report (owner step: needs REAPER to verify)
- [ ] T010 [US3] Host Export Project MIDI from the scratch project if the installed host version supports it scripted, else stop and record the export `unavailable` (never a manual step; needs REAPER)
- [X] T011 [US3] `cmake/owner/reaper_roundtrip.cmake`: SKIPPED exit 4 without `-DREAPER`, DRY_RUN listing, scratch import+edit, reimport of the export through `reaper_import.cmake`, both `mg_oracle_daw_delta` runs, `roundtrip-record.json` (host version, edit, export method, SHA-256 of input, export and three reports); never touches a user project, never runs in a gate, CI or the paid window
- [ ] T012 [US3] Owner run after the REAPER install; record the roundtrip evidence (not this feature's window)

Implementation notes (F27, 2026-12-16): T009's edit mode is in `tools/daw/reaper_import_check.lua` (`MG_REAPER_EDIT`), and
T011's runner is `cmake/owner/reaper_roundtrip.cmake` (self-tests only: SKIPPED without REAPER, DRY_RUN; no REAPER run here).
For T010, REAPER's Export project MIDI shows its own dialog, so it is not used. The script writes the SMF itself from
REAPER's take events (`MIDI_GetAllEvts`, format 1, 960 PPQ) and records the export method as
`scripted: MIDI_GetAllEvts to SMF`. Every run starts a fresh REAPER instance with a seeded scratch reaper.ini
(`midiimport` answers, see MG-1156), so no person answers a dialog. A run that blocks ends at its timeout as `not-run`.
T009, T010 and T012 are verified only by the operator run (Music session).

## Dependencies

T001-T002 before T003; T004 before T008; T005 before T006-T007. Part B (T009-T012) depends on the owner's REAPER install
and on Part A; it does not block Part A.

## Parallel examples

T001 and T002 are independent of T005.

## Implementation strategy

Part A now (MVP = US1); Part B left open for the owner run, per the lead's brief.
