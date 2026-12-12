---
description: "Tasks for MG-1266 MusicXML dynamics from note velocities"
---

# Tasks: MusicXML dynamics from note velocities

**Input**: Design documents from `specs/1266-mg-1266-musicxml-dynamics-from-note-velocities/`

**Tests**: required (constitution V; spec SC-001..SC-003).

## Phase 1: Setup

- [ ] T001 Register the Qt-free check `core.musicxml_dynamics` (program `musicxml_dynamics_check`, runner mg_core_tests, PASS_REGULAR_EXPRESSION "musicxml_dynamics_check: OK") in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Write tests/core_standalone/musicxml_dynamics_check.cpp: planted ramp one level per bar (velocities 30, 50, 64, 80, 96, 112 -> pp p mp mf f ff; exactly 6 marks in that order, each before the first note of its bar, `<sound dynamics>` = round(100*v/90)), a flat song (all 80 -> exactly 1 mark), a return to an earlier level (marked again), a tie across a bar (no mark), a chord with velocities 40 and 100 (level f), and the report's `velocities` item as `changed`

## Phase 3: User Story 1 - The score shows how loud the notes are (P1)

**Goal**: per-part dynamics marks from velocities (FR-001..FR-005).
**Independent test**: `ctest -R core.musicxml_dynamics`.

- [ ] T003 [US1] Add the band function to src/export/package.cpp: ppp 1-23, pp 24-39, p 40-55, mp 56-71, mf 72-87, f 88-103, ff 104-119, fff 120-127
- [ ] T004 [US1] In `toMusicXml` (src/export/package.cpp) write, in voice 1 right before the onset's first note and after any tempo flush, `<direction placement="below"><direction-type><dynamics><LEVEL/></dynamics></direction-type><sound dynamics="D"/></direction>` at a part's first onset and at each onset whose level (loudest note over all layers) differs from the last mark; none on tie carry, none in extra voices; percussion parts too
- [ ] T005 [US1] Change the `velocities` item to disposition `changed`, detail "velocities of N notes written as M dynamics marks", and update the unsupported line in src/export/package.cpp

## Phase 4: Polish

- [ ] T006 Update tests/core_standalone/r6_export_drop_report_check.cpp (velocities item disposition), tests/scripts/r6_export_report_check.cpp, tests/journeys/r6/goldens/cli.txt (`counts.velocities` stays a count of the changed items) and regenerate tests/fixtures/r6_export/planted.export_report.json (explicit version change)
- [ ] T007 Build Release through the build token and run `core.musicxml_dynamics`, `export.musicxml_xsd`, `core.r6_export_drop_report`, `cli.r6_export_report`, the journeys cli test

## Dependencies

MG-1267 T004 (voice layers) and MG-1269 T004 (percussion parts) -> T002 -> T003 -> T004 -> T005 -> T006 -> T007.

## Implementation Strategy

US1 is the whole feature; it lands last among the MusicXML writer changes so each golden is regenerated once.
