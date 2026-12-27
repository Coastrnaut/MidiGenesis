# Feature Specification: The song's plan comes back from its MIDI file (MG-3923)

**Feature Branch**: `feat/r7-g093-export`
**Created**: 2026-12-22
**Status**: Draft
**Input**: part d of MG-2119 (CAP-0502 AC-5). With song marks on, a MIDI export carries the plan fields, and re-importing the file
restores them. Test `backlog.cap_0502.ac05_plan_fields_round_trip_midi`. The parts already written for this split (user story 4,
FR-004, SC-004, plan §d, tasks T010-T013) are in
[specs/2119-mg-2119-exported-midi-or-package-system-persist-part-2-of-2](../2119-mg-2119-exported-midi-or-package-system-persist-part-2-of-2/spec.md).

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Is a section's tension written always or only when declared? → A: Always: a song's sections always carry a tension target (the
  "only when declared" rule of MG-2119's plan is the package arrangement's optional tension, which this file mark does not use).
- Q: Where does a section's start come from on import? → A: From the mark's own tick (the bar at that tick), so a section always sits
  where the file puts it.
- Q: What happens when every section mark is unreadable? → A: Each is warned and left out, and the sections then come from the plain
  section markers, as today; only readable section marks replace them.
- Q: Must energy and tension be exactly equal after the round trip, or close? → A: Exactly equal: the numbers are written so that
  reading them gives the same value.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The plan comes back from the file (Priority: P1)

A person exports a song as MIDI with song marks on and later imports that file again, in MidiGenesis. Today the chords and the part
roles come back, but the section plan (each section's energy and tension targets) and the motifs are lost, so the song's plan has to be
rebuilt by hand.

**Why this priority**: it is the whole feature (CAP-0502 AC-5).

**Independent Test**: export with song marks a song with chords, four sections carrying energy and tension, two motifs and part roles.
Re-import the file: all five come back equal.

**Acceptance Scenarios**:

1. **Given** song marks are asked for, **When** the song is exported and re-imported, **Then** its chords, section energy, section
   tension, motifs and part roles equal the source.
2. **Given** song marks are not asked for, **When** the song is exported, **Then** the file is byte-identical to today's export.
3. **Given** a file whose plan mark cannot be read, **When** it is imported, **Then** the import warns, naming the mark's place, and
   keeps the rest of the song.
4. **Given** the check reads the plan back with every section's energy reset (planted fault `energy-dropped`), **Then** the check
   fails.

### Edge Cases

- A song with no sections and no motifs, with song marks on: no plan mark is written.
- A file with plan marks but also plain section markers: the plan marks give the sections; the plain markers are still written for
  other programs.
- A file without plan marks reads exactly as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With song marks on (`studio export --song-marks`, for `--format mid` and for the package's full_composition.mid), the
  MIDI export MUST carry each section (label, type, start, length in bars, energy, tension) and each motif (id, degrees, durations,
  provenance) as marked text events, beside the chord and role marks.
- **FR-002**: The import MUST restore the sections and motifs from those marks; the restored values MUST equal the exported ones
  exactly, and each section starts at the bar of its mark's tick. Readable section marks replace the sections from the plain markers;
  when none is readable, the plain markers give them as today.
- **FR-003**: A plan mark that cannot be read MUST be left out with the warning `import.plan_mark_ignored`, giving its track and tick.
- **FR-004**: Without song marks, the export bytes MUST be unchanged, and a file without plan marks MUST import as before.
- **FR-005**: The check MUST fail for the planted fault `energy-dropped`.
- **FR-006**: The test runs offline, with no provider call and no spend.

### Key Entities

- **Plan mark**: a text event carrying one section or one motif of the song's plan.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 5 plan fields (chords, section energy, section tension, motifs, roles) are equal after the round trip.
- **SC-002**: The export without song marks is byte-identical to compositionToSmf alone, for the same song.
- **SC-003**: 1 warning for 1 malformed mark, and the rest of the song is kept.

## Assumptions

- Song marks stay opt-in (MG-1527/1532); "energy curve" means the per-section energy targets.
- The plan marks and their reader already exist (MG-2723: `mg:section`, `mg:motif`, `mg:motif_note`, the warning
  `import.plan_mark_ignored`), written today only by `mg export` / `mg midi-export --plan-marks`; this feature reuses them.
- Contract change: the `song_marks` option of `studio export` now also writes sections and motifs; its description and the
  generated command catalogue are updated with it.
- Section locks are not plan fields; an imported song has no locks.
- MG-2119 part 1 (MG-2118 parts) and the other MG-2119 parts are separate ids.
