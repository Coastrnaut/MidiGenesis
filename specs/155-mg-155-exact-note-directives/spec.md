# Feature Specification: MG-155 Exact note directives

**Feature Branch**: `worktree-agent-adefbcd3f17585aff` (spec directory `155-mg-155-exact-note-directives`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-155 Exact note directives: Allow explicit notes, velocity, articulation, controller and pitch bend patches with bounded regions. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Valid MIDI and no unintended changes beyond region. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: How is a patch written? → A: Text `PATCH TRACK <name> BARS a..b { op; op; ... }` (or `BAR n`) with ops `CLEAR [NOTES|CONTROLS|ALL]` (default ALL), `NOTE <pitch> AT BAR n [BEAT b] LENGTH <duration> [VELOCITY v] [ARTICULATION a]`, `VELOCITY v`, `ARTICULATION a`, `CC n = v AT BAR n [BEAT b]`, `BEND v AT BAR n [BEAT b]`. JSON: document `patches` [{`track`, `from`, `to`, `ops` [{`op` enum clear|note|velocity|articulation|cc|bend, `target`?, `pitch`?, `at`?, `length`?, `velocity`?, `articulation`?, `controller`?, `value`?}]}]. New keywords: ARTICULATION, BEND, CC, CLEAR, LENGTH, NOTE, PATCH, VELOCITY (NOTES, CONTROLS, ALL are words).
- Q: Which events count as "inside the region"? → A: The region is [start of bar a, start of bar b+1) in ticks. A note is inside when start ≥ region start and end ≤ region end; controls when their tick is inside. Region-wide operations (CLEAR, VELOCITY, ARTICULATION) affect only inside events; notes crossing a boundary are left untouched and reported (`mgl.patch.boundary_note`, warning). New notes and controls must lie inside (`mgl.patch.outside_region`).
- Q: How are positions mapped to ticks? → A: Through the plan timeline (MG-151); the region's start and end ticks must equal the composition time map's bar starts (`mgl.patch.timeline_mismatch` otherwise), so the plan and score agree before anything changes.
- Q: Which locks apply to which operations? → A: Locked track: every op refused (`mgl.patch.locked_track`). Locked note inside the region: CLEAR, VELOCITY, ARTICULATION refused if they would change it (`mgl.patch.locked_note`). Locked section overlapping the region: every op refused (`mgl.patch.locked_section`). Locked chord overlapping the region: note-adding/removing ops (NOTE, CLEAR of notes) refused (`mgl.patch.locked_chord`); expression ops allowed. All patches of a document form one transaction.
- Q: How are "valid MIDI" and "no unintended changes" demonstrated? → A: A fixture composition (JSON, independent of MGL) plus patches with a hand-computed oracle of resulting region contents; a whole-composition comparison of everything outside the region (all tracks, controls, chords, sections, metadata, time map); export to MIDI, read back, `validateComposition` without errors and patch notes found at the same ticks; 1,000 seeded random patches checked the same way.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write exact notes into a bounded region (Priority: P1)

A composer (or an assistant acting for them) fixes a passage by hand: in bars 5–6 of the LEAD track,
remove what is there and write three exact notes with given pitch, position, length, velocity and
articulation. The patch names its region explicitly; everything outside the region stays exactly as it
was, and the result is a valid MIDI score.

**Why this priority**: This is the acceptance criterion ("valid MIDI and no unintended changes beyond region").

**Independent Test**: Apply a patch to a fixture composition; compare every note, controller, track and global field outside the region with the original (must be identical); export to MIDI and re-import; validate.

**Acceptance Scenarios**:

1. **Given** a composition with notes across bars 1–8 and the patch `CLEAR; NOTE D5 AT BAR 5 BEAT 1 LENGTH 1/4 VELOCITY 96`, **When** applied to region bars 5..6, **Then** all notes fully inside bars 5–6 are replaced by the patch notes and everything else is byte-identical in the saved score.
2. **Given** the patched composition, **When** exported to MIDI and read back, **Then** the file is valid and the patch notes are present with the same ticks, pitches and velocities.
3. **Given** a note directive that starts or ends outside the region, **Then** the whole patch is refused and the composition is unchanged.

---

### User Story 2 - Respect locks (Priority: P1)

Patches never change locked material: a locked track, a locked note inside the region, a locked section
overlapping the region, or (for note-adding/removing operations) a locked chord overlapping the region
make the whole patch fail with a typed error; nothing is changed.

**Why this priority**: Lock invariants are a hard project rule.

**Independent Test**: For each lock kind, apply a patch that would touch it; check the error code and that the composition is unchanged.

**Acceptance Scenarios**:

1. **Given** a locked note in bar 5, **When** `CLEAR` or `VELOCITY 80` targets bars 5..6, **Then** `mgl.patch.locked_note` and no change.
2. **Given** a locked track, **Then** `mgl.patch.locked_track` for any patch on it.

---

### User Story 3 - Velocity, articulation, controller and pitch-bend edits (Priority: P2)

Within the region, a composer sets the velocity or articulation of the existing notes, inserts
controller changes (e.g. sustain pedal CC 64) and pitch bends at exact positions.

**Why this priority**: Named scope; expression edits are common bounded fixes.

**Independent Test**: Apply each operation and compare with a hand-computed oracle.

**Acceptance Scenarios**:

1. **Given** `VELOCITY 70` on bars 5..6, **Then** every unlocked note fully inside the region has velocity 70 and no other note changes.
2. **Given** `CC 64 = 127 AT BAR 5` and `BEND 4096 AT BAR 5 BEAT 3`, **Then** those control events exist at the exact ticks; an existing event of the same kind and controller at the same tick is replaced.

### Edge Cases

- Notes crossing a region boundary are never changed or removed by region-wide operations; they are reported as warnings.
- A patch that names a track the composition does not have is refused.
- The plan timeline and the composition time map must agree on the region's bar boundaries; otherwise the patch is refused.
- Several patches in one document apply in order, all-or-nothing as a group.
- Empty regions (from > to), regions beyond the plan end, and positions inside a pickup bar follow the MG-151 time rules.
- Pitch, velocity, controller numbers/values and bend values outside MIDI ranges are refused before anything is applied.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: MGL MUST express patches: a target track, a bounded region of whole bars, and an ordered list of operations — clear (notes, controls or all), exact note (pitch, position, length, optional velocity and articulation), set velocity, set articulation, controller change (number, value, position), pitch bend (value, position) — in text and JSON.
- **FR-002**: Applying patches MUST change only events wholly inside the region on the target track; all other tracks, events and composition fields MUST remain identical.
- **FR-003**: Applying patches MUST be transactional: on any error nothing changes.
- **FR-004**: Patches MUST refuse to change locked material (track, note, section; chords for note-adding/removing operations) with typed errors.
- **FR-005**: The patched composition MUST be valid MIDI: values in MIDI ranges, positive durations, events inside the region, and an export/import roundtrip that preserves the patched events.
- **FR-006**: Invalid patches MUST be refused with stable codes (`mgl.patch.*` and existing `mgl.parse.*`/`mgl.schema.*`/`mgl.time.*`), JSON paths and source locations.
- **FR-007**: Applying patches MUST report what changed (notes added, removed and modified; controls added and replaced; warnings).
- **FR-008**: Existing MGL fixtures, canonical JSON and diagnostics MUST remain unchanged; additions are optional within MGL version 1.
- **FR-009**: Patching MUST be available in the core-only build and perform no I/O.

### Key Entities

- **Patch**: track name, region (from bar, to bar), operations.
- **Operation**: clear / note / velocity / articulation / controller / bend with its arguments.
- **Patch report**: counts of added/removed/modified notes and added/replaced controls, warnings.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every fixture patch, 100% of events outside the region (all tracks) and all non-track composition fields are identical before and after.
- **SC-002**: 100% of patched compositions export to MIDI, re-import, and validate without errors, with patch notes at identical ticks and pitches.
- **SC-003**: 100% of lock-violating patches fail with the expected code and leave the composition identical.
- **SC-004**: 100% of negative manifest cases report the expected code at the expected path.
- **SC-005**: 1,000 seeded random patches on random compositions satisfy SC-001 and SC-002 or fail transactionally.
- **SC-006**: All historical tests and fixtures remain green in Debug, Release and core-only builds.

## Assumptions

- The composition (score of record) is the patch target; MGL stores the patch as plan data and never stores rendered events elsewhere.
- Regions are whole bars; sub-bar regions are out of scope (a later feature may add them).
- Non-goals: undo history (MG-159 transactions), tempo/meter edits, program changes, multi-track patches in one operation, automatic quantization.
