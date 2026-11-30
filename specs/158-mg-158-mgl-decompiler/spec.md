# Feature Specification: MG-158 MGL decompiler

**Feature Branch**: `worktree-agent-a9d2d4b6b5aacb7bc` (spec directory `158-mg-158-mgl-decompiler`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-158 MGL decompiler: Extract editable structure and exact-note fallbacks from existing projects/MIDI. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Supported event roundtrip; unsupported expressive events clearly reported. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers (offline core code; MIDI arrives
as bytes; no rights, credentials or spend involved).

- Q: How are notes and expressive events represented in the plan? → A: Tracks get no ENGINE (an engine would regenerate
  material). Each track with events gets one PATCH covering MGL bars 1..last bar: one `NOTE <pitch> AT BAR b BEAT r LENGTH d
  VELOCITY v [ARTICULATION a]` per note (articulation only when not normal; pitches spelled with sharps, C4 = 60), `CC n = v AT …`
  per controller change, `BEND v AT …` per pitch bend. Lengths use the smallest exact duration: `ticks / (4·PPQ)` reduced; when
  the reduced denominator is not a power of two it becomes a tuplet `A:N` with A = its odd factor and N = the largest power of
  two below A; values whose terms exceed the MGL limit (65536) are unsupported (`mgl.decompile.unrepresentable`).
- Q: What exactly is "supported" and compared in the roundtrip? → A: Time map (PPQ, tempo ticks and microseconds per quarter,
  meters), key, sections (renamed label, type, start, bars, energy, tension), chords split per bar (start, length, symbol,
  root, pitch classes, bass), tracks (renamed name, role, channel, program), notes (start, duration, pitch, velocity,
  articulation), controller changes and pitch bends. Compared through a canonical projection after `compile(decompile(c))`.
- Q: Which items are unsupported and how are they reported? → A: One diagnostic per kind with count and the first score
  location (`/tracks/i/...`): `mgl.decompile.pressure` (channel/poly pressure, warning), `mgl.decompile.program_change`
  (program changes other than the track program at tick 0, warning; the first matching one is absorbed as PROGRAM),
  `mgl.decompile.overlap` (same-pitch overlapping notes; later notes dropped, warning), `mgl.decompile.duplicate_control`
  (two events of the same kind/controller at one tick; the last kept, warning), `mgl.decompile.unrepresentable` (warning),
  `mgl.decompile.chord` (chords that cannot be placed per bar, e.g. not on bar boundaries, not dividing the bar, symbol not
  in MGL grammar, or bars without chords inside a harmony; all chords dropped, warning); notes for information that MGL v1 does not
  carry: `mgl.decompile.lock` (track/section/chord/note locks; chord locks are not turned into harmony `LOCK` because MG-155 patches refuse to add notes under locked chords, which would break the exact-note fallback), `mgl.decompile.motif` (motif tags and motif definitions),
  `mgl.decompile.key_change`, `mgl.decompile.mute_solo`, `mgl.decompile.engine` (recorded engines not re-run),
  `mgl.decompile.metadata`, `mgl.decompile.chord_split` (multi-bar chords split per bar), `mgl.decompile.rename`,
  `mgl.decompile.section_fill` (gap or tail sections added). Tempo maps whose MIDI value does not survive the BPM
  conversion are reported `mgl.decompile.unrepresentable`.
- Q: How are sections and harmony laid out? → A: Sections must tile bars from score bar 0; gaps become filler sections
  `GAP_<n>`, a tail section `TAIL` covers events after the last section, overlapping sections are refused as structure
  (`mgl.decompile.sections`, warning) and replaced by one section `ALL`. Without sections there is one section `ALL` covering the
  events (at least 1 bar). Harmony: one HARMONY `<SECTION>_H` per section that has chords, referenced by the section, one
  harmony bar per score bar (chords splitting the bar equally). Section type kept when it is an MGL identifier other than
  `custom`.
- Q: How are names, determinism and limits handled? → A: Names: valid identifiers that are not keywords are kept; others
  are sanitized (non-identifier characters → `_`, leading digit → prefix `T_`/`S_`, keywords → suffix `_`), duplicates get
  `_2`, `_3`…; each change is a note `mgl.decompile.rename`. Output depends only on the input (no time, no randomness).
  MIDI bytes go through `readSmf` + `smfToComposition` (limits of the MIDI reader); import warnings become notes
  `mgl.decompile.import`. Malformed MIDI fails with `mgl.decompile.midi` carrying the reader's code.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Turn an existing composition into an editable plan (Priority: P1)

A composer has an existing MidiGenesis project or a MIDI file. They want an MGL plan they can read and edit: the
tempo and meter map, key, sections, harmony and tracks become plan statements, and every note and supported
controller event is kept exactly as an exact-note directive, so compiling the plan reproduces the music.

**Why this priority**: The acceptance criterion is the supported-event roundtrip; without it nobody can move existing
work into MGL.

**Independent Test**: Decompile a hand-written composition and a generated song, compile the plan, and compare all
supported events.

**Acceptance Scenarios**:

1. **Given** a composition with tempo and meter changes, sections, chords and tracks with notes, controller changes and pitch bends, **When** decompiled and compiled again, **Then** time map, sections, chords (per bar), track names/roles/channels/programs, notes (pitch, start, length, velocity, articulation), controller changes and pitch bends are identical.
2. **Given** a MIDI file, **When** decompiled, **Then** the same holds relative to the composition imported from that file, and import warnings are carried into the report.

---

### User Story 2 - Unsupported expressive events are reported, never silently lost (Priority: P1)

Events and properties that MGL cannot express (channel and polyphonic pressure, mid-track program changes, locks,
motif tags, key changes, mute/solo, overlapping same-pitch notes) are listed with their count and location; nothing
disappears without a diagnostic.

**Why this priority**: Second half of the acceptance criterion.

**Independent Test**: Decompile a composition containing each unsupported kind; every kind appears in the report with
its count, and the roundtrip of the supported events still holds.

---

### User Story 3 - Readable structure (Priority: P2)

The plan names tracks and sections with valid MGL names (renaming and reporting where needed), groups the harmony per
section, and prints as canonical MGL text so it can be edited by hand.

**Why this priority**: "Editable structure" in scope.

**Independent Test**: The decompiled plan passes validation and formats as canonical text that parses back to the same plan.

### Edge Cases

- Empty composition (no tracks, no notes); tracks without notes; compositions without sections or chords.
- Chords spanning several bars (split per bar and reported), several chords in one bar, bars without any chord, chord symbols outside the MGL grammar.
- Sections with gaps or overlaps, sections not starting at bar 0, events after the last section.
- Note lengths and positions needing tuplets (humanized timing), notes at tick 0, the highest and lowest MIDI pitches.
- Track or section names that are not valid identifiers, duplicate names, keyword names.
- Malformed MIDI input (refused with the import error).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST produce a plan from a composition with PPQ, tempo and meter changes, key, sections, harmony and tracks.
- **FR-002**: Every note, controller change and pitch bend MUST be expressed as an exact-note directive so that compiling the plan reproduces them exactly.
- **FR-003**: Events and properties the plan cannot express MUST be reported with a stable code, a count and the score location; no event is dropped without a diagnostic.
- **FR-004**: Names MUST be valid, unique MGL identifiers; every rename MUST be reported.
- **FR-005**: The plan MUST pass semantic validation and format as canonical text.
- **FR-006**: MIDI input MUST be accepted through the existing MIDI import, with its warnings forwarded; malformed MIDI is refused.
- **FR-007**: Decompilation MUST be deterministic, perform no file, network or process access (MIDI is given as bytes) and be available in the core-only build.
- **FR-008**: Existing fixtures, canonical JSON, diagnostics and historical gates MUST remain unchanged.

### Key Entities

- **Decompile result**: the plan, diagnostics (renames, splits, unsupported events with counts), and a mapping from score tracks to plan tracks.
- **Roundtrip projection**: the supported events of a composition in a canonical, comparable form.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a hand-written fixture composition and for generated songs of 3 presets, 100% of supported events are identical after decompile → compile.
- **SC-002**: For a fixture containing every unsupported kind, 100% of those kinds are reported with the correct counts.
- **SC-003**: 100% of decompiled plans validate and format canonically (format → parse gives the same plan).
- **SC-004**: All historical tests remain green in Debug, Release and core-only builds.

## Assumptions

- Depends on the MG-157 compiler for the roundtrip check and on the existing MIDI import.
- Non-goals: inferring engines, themes or motifs from notes (the notes stay exact); recovering pickups; preserving locks in the plan (MGL v1 plans carry no locks); file I/O.
