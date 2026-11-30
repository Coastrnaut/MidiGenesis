# Feature Specification: MG-154 Arrangement language

**Feature Branch**: `worktree-agent-adefbcd3f17585aff` (spec directory `154-mg-154-arrangement-language`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-154 Arrangement language: Express track roles, instrumentation, energy curves, density and section-specific strategies. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Five-minute reference plan compiles with seven roles and exact boundaries. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: How are instrumentation, density and section overrides written? → A: Track items `INSTRUMENT <catalog name>`, `DENSITY <0..1>` and repeatable `IN <SECTION> { ENGINE id; DENSITY x; PARAM a = v; VARIATION v; MUTE }` (one per section); JSON track fields `instrument`, `density`, `overrides` [{`section`, `engine`?, `density`?, `params`?, `variation`?, `mute`? (only `true`)}]. Sections: `ENERGY a TO b` → JSON `energy_to` (requires `energy`). New keywords: DENSITY, IN, INSTRUMENT, MUTE, TO.
- Q: How are MIDI channels and programs chosen when not given? → A: Explicit CHANNEL wins (two tracks on one channel with different programs → warning `mgl.arr.channel_conflict`). Otherwise drum and percussion roles get channel 10; other tracks take the lowest free channel 1..16 except 10, in declaration order, after explicit channels are reserved; none free → `mgl.arr.too_many_tracks`. Program: explicit PROGRAM, else the instrument's program, else the role's default instrument; drum roles report program 0.
- Q: What counts as "exact boundaries"? → A: Section start/end ticks are exact integers from the MG-151 timeline (bar starts); seconds come from the canonical score time map and must equal the oracle within 1 microsecond; the reference plan's end is exactly 300 s (288,000 ticks at PPQ 480, 120 BPM).
- Q: How is the energy curve defined? → A: Per bar: in a section of n bars with `ENERGY a TO b`, bar k (0-based) has `a + (b − a)·k/(n − 1)` (n = 1 → a); `ENERGY a` alone is flat; sections without energy have no value (absent). Cells carry the section's energy start and end.
- Q: How is the acceptance demonstrated? → A: `tests/fixtures/mgl/arrangement/five_minute.mgl` (seven roles: drums, bass, piano, lead, pad, strings, arpeggio; sections 8+32+24+16+32+24+14 = 150 bars) with a hand-computed `oracle.json` (section ticks/seconds, track channels/programs, selected cells, energy samples), plus a negative manifest `cases.json` and a skeleton save/load roundtrip.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compile a full-length arrangement plan (Priority: P1)

A composer writes a five-minute plan with seven tracks in seven different roles (drums, bass,
piano, lead, pad, strings, arpeggio) across several sections. MidiGenesis compiles the plan into
an arrangement: every section's exact start and end (bar, tick and seconds), every track's role,
instrument, MIDI channel and program, and for every track in every section the strategy (engine),
density, parameters and energy that apply there. The compiled arrangement can seed a composition
skeleton (sections, tracks, tempo and meter) for later generation.

**Why this priority**: This is the acceptance criterion.

**Independent Test**: Compile the reference plan; compare the section boundary table, the track table and the per-section cells with a hand-computed oracle; the plan ends at exactly 300 seconds.

**Acceptance Scenarios**:

1. **Given** the reference plan (120 BPM, 4/4, 150 bars, seven roles), **When** compiled, **Then** the plan ends at tick 288,000 = exactly 300 seconds, every section boundary is at the oracle tick, and seven tracks with seven distinct roles are listed.
2. **Given** the compiled arrangement, **When** a composition skeleton is built, **Then** its sections, tracks (role, channel, program, engine) and time map agree with the arrangement and contain no notes.

---

### User Story 2 - Section-specific strategies and density (Priority: P1)

A composer sets a track's default engine and density and overrides them for particular sections
(`IN CHORUS { ENGINE ...; DENSITY 0.9 }`), or mutes a track in a section. Overrides apply only to
their section; everything else keeps the track default.

**Why this priority**: Section-specific strategies are named scope and drive arrangement contrast.

**Independent Test**: Compile a plan with overrides and compare each cell's engine, density, parameters and mute flag with the oracle.

**Acceptance Scenarios**:

1. **Given** a lead track with default density 0.5 and `IN CHORUS { DENSITY 0.9 }`, **Then** the chorus cell has density 0.9 and other cells 0.5.
2. **Given** an override for a section the track does not play in, **Then** the plan is refused naming the section.

---

### User Story 3 - Instrumentation and energy curves (Priority: P2)

A composer names an instrument from the built-in instrument catalog (`INSTRUMENT electric_bass`)
and shapes energy over time with ramps per section (`ENERGY 0.3 TO 0.8`). The compiled arrangement
gives each track its instrument's program and range, and an energy value for every bar
(linear within a section).

**Why this priority**: Instrumentation and energy are named scope; generators consume them later.

**Independent Test**: Compare per-bar energy and instrument programs with the oracle.

**Acceptance Scenarios**:

1. **Given** `SECTION BUILD 8 BARS { ENERGY 0.2 TO 0.9 }`, **Then** bar 1 of the section has energy 0.2, the last bar 0.9, and intermediate bars are linear.
2. **Given** an unknown instrument name, **Then** the plan is refused with the nearest catalog name as a hint.

### Edge Cases

- Tracks without explicit channels get channels automatically (drum roles on MIDI channel 10, others in declaration order skipping 10); more melodic tracks than free channels is refused.
- Two tracks with the same explicit channel and different programs: warning, not error.
- A track without `SECTIONS` plays in every section; a track without an engine has no strategy in any cell unless an override sets one.
- Plans without sections compile to an empty section table and no cells (time map only).
- Instrument whose role differs from the track role: warning.
- A section ramp `ENERGY a TO b` on a 1-bar section uses `a`.
- Plans with mixed meters and tempo changes still report exact ticks; seconds come from the tempo map.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A track MUST accept an instrument name from the built-in catalog, a density 0..1, and section overrides (engine, density, parameters, variation, mute), in text and JSON.
- **FR-002**: A section MUST accept an energy ramp end value (`ENERGY a TO b`).
- **FR-003**: The system MUST compile a validated plan into an arrangement: section table (name, type, start/end bar, start/end tick, start/end seconds, energy start/end, tension), track table (name, role, instrument, channel, program, engine, density), and one cell per active track per section (engine, density, parameters, variation, muted, energy).
- **FR-004**: Overrides MUST apply only to their section; parameters merge over the track defaults and are validated against the engine in force in that section.
- **FR-005**: The system MUST produce a per-bar energy curve (linear within each section).
- **FR-006**: The system MUST build a composition skeleton (sections, tracks, time map, no notes) from the arrangement.
- **FR-007**: Invalid arrangement input MUST be refused with stable codes (`mgl.arr.*`, existing `mgl.sem.*`), JSON paths and source locations; questionable but valid input yields warnings.
- **FR-008**: Existing MGL fixtures, canonical JSON and diagnostics MUST remain unchanged; additions are optional within MGL version 1.
- **FR-009**: The arrangement compiler MUST be available in the core-only build and perform no I/O.

### Key Entities

- **Arrangement**: section table, track table, cells, end tick, end seconds.
- **Section row**: name, type, bars, start/end bar, start/end tick, start/end seconds, energy start/end, tension.
- **Track row**: name, role, instrument, channel, program, default engine, default density.
- **Cell**: track, section, engine, density, parameters, variation, muted, energy.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The five-minute reference plan compiles with seven distinct roles, ends at exactly 300.000 seconds (to the microsecond), and 100% of section boundaries match the oracle ticks.
- **SC-002**: 100% of cells in the reference plan match the oracle (engine, density, mute, energy).
- **SC-003**: The skeleton built from the reference plan has the same section boundaries and tracks and survives composition save/load unchanged.
- **SC-004**: 100% of negative manifest cases report the expected code at the expected path.
- **SC-005**: All historical tests and fixtures remain green in Debug, Release and core-only builds.

## Assumptions

- Roles are the existing score track roles; instruments come from the existing instrument catalog; engines and parameter contracts from the existing strategy registry.
- Energy values are plan intent (0..1); generators interpret them later (MG-157 onwards).
- Non-goals: generating notes, mixing/automation, audio rendering, choosing instruments automatically, orchestration rules beyond role/instrument consistency warnings.
