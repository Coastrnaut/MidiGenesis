# Feature Specification: MG-2071 Trap and lo-fi drum idioms

**Feature Branch**: `feat/w1-misc-eval` (folder `2071-mg-2071-evaluation-rhythm-system-create`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: ledger AC-1..AC-3 of MG-2071 (CAP-0477, part 1); lead brief 2026-12-19 (preset-specific steps beside MG-2073's step, shared drum engines untouched, explicit version note, bands and goldens updated with their writers).

## Clarifications

### Session 2026-12-19

- Q: Which part is the swing ratio measured on? → A: The drum part only, because the pitched parts are humanized after the swing and their onsets do not show the grid ratio; the test also checks that the preset's recorded groove (light sixteenth swing at 0.25) gives a ratio in 1.1..1.3, so a seed with few swung drum onsets is still covered.
- Q: Should the trap roll apply in a closing drum fill beat? → A: Yes; the fill's toms, snares and kicks are kept and only the hi-hat onsets of that beat are replaced by the roll.
- Q: Should the new behaviour sit behind a switch? → A: No; it is the preset's idiom and applies by default for the two presets, marked by the version note (metadata `drum_idioms` = `mg-2071-v1`), as the lead brief asks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Trap hi-hat roll into each section (Priority: P1)

As a musician generating a trap song, I want the hi-hat to roll in fast 32nd notes in the last beat before each section change, so the transitions sound like trap.

**Why this priority**: the hi-hat roll is the most recognisable trap idiom and the main audible change.

**Independent Test**: generate the trap preset (default request, seeds 1..8) and read the drum part around every section change.

**Acceptance Scenarios**:

1. **Given** a trap song, **When** a section with sounding hi-hats is followed by another section, **Then** the last beat of that section holds closed hi-hat onsets on every 32nd note of the beat (8 onsets in 4/4), and no other hi-hat onset lies in that beat.
2. **Given** a trap song, **Then** the last section of the song (no section change after it) has no roll in its last beat, and no roll lies anywhere else.
3. **Given** a preset other than trap and lo-fi hip-hop, **Then** its output is byte-identical to before.

### User Story 2 - Lo-fi swing ratio pinned (Priority: P2)

As a musician generating lo-fi hip-hop, I want the sixteenths lightly swung (about 1.2:1), so the groove sounds relaxed and not straight or shuffled.

**Independent Test**: generate the lo-fi hip-hop preset (seeds 1..8) and measure, on the drum part, every onset on the second sixteenth of an eighth-note pair.

**Acceptance Scenarios**:

1. **Given** a lo-fi hip-hop song, **When** the ratio of the first to the second sixteenth of each swung pair is measured on the drum part, **Then** every ratio lies between 1.1 and 1.3, at least one swung pair exists across the 8 seeds, and the preset's groove template ratio lies in the same range.

### User Story 3 - Lo-fi lazy beat-2 snare (Priority: P2)

As a musician generating lo-fi hip-hop, I want the snare on beat 2 placed slightly late while the snare on beat 4 stays on the grid, for the "lazy" lo-fi backbeat.

**Independent Test**: generate the lo-fi hip-hop preset (seeds 1..8) and read the snare onsets near beats 2 and 4 of every bar.

**Acceptance Scenarios**:

1. **Given** a lo-fi hip-hop song, **Then** every snare onset near beat 2 lies late by a fixed small amount (a 32nd of a beat), and every snare onset near beat 4 lies exactly on the beat.

### Edge Cases

- A section whose drum part has no hi-hats (thinned at low energy, or no drums in the arrangement) gets no roll.
- A section of one beat or less: the roll replaces the hats of its last beat only.
- Non-4/4 bars: the roll covers the last beat of the section's last bar (8 onsets per beat); the late snare applies only to the second beat of simple-metre bars with four beats.
- Locked tracks and user requests that name other drum strategies still get the step only when the preset is trap or lo-fi hip-hop and the track is a Drums track.
- Notes of other drum instruments (kick, snare fill, toms, crash, open hat) in the roll beat are kept.
- A section that repeats an earlier section's material (shared-section copy) gets its roll from the step itself, applied after the copy, so the song's last section never ends in a roll.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For the trap preset, after the song is assembled, every Drums track replaces the closed and pedal hi-hat onsets (open hats kept) in the last beat of each section that is followed by another section, and that has at least one closed or pedal hi-hat onset, with 8 closed hi-hat onsets on the 32nd-note grid of that beat, velocities rising from soft to loud.
- **FR-002**: For the lo-fi hip-hop preset, the existing light sixteenth swing (ratio 13:11, about 1.18) is kept; a test pins the ratio to 1.1..1.3.
- **FR-003**: For the lo-fi hip-hop preset, every snare onset on beat 2 of a four-beat simple-metre bar in a Drums track moves late by a 32nd of a beat; snares on beat 4 stay on the grid.
- **FR-004**: The two steps carry an explicit version note: the song's metadata records `drum_idioms` = `mg-2071-v1` for those two presets only, and the generation report gains one note naming the step.
- **FR-005**: Every other preset produces byte-identical output; the shared drum engines are not changed.
- **FR-007**: The steps take no random draws; the same request and seed give the same bytes.
- **FR-006**: The trap and lo-fi hip-hop measured preset bands and the preset hash golden are re-measured with their writers, and the change is recorded as an intended preset version change.

### Key Entities

- **Section change**: the boundary between a section and the next one in the song's section list.
- **Swung pair**: two sixteenths that make up one eighth note; the swing ratio is the length of the first divided by the length of the second.

## Success Criteria *(mandatory)*

- **SC-001**: In 8 of 8 trap seeds, every section change with sounding hi-hats is preceded by an 8-onset 32nd-note roll (test `backlog.cap_0477a.ac01_trap_hihat_roll_at_transition`).
- **SC-002**: In 8 of 8 lo-fi seeds, every measured swing ratio lies in 1.1..1.3 (test `backlog.cap_0477a.ac02_lofi_swing_ratio`).
- **SC-003**: In 8 of 8 lo-fi seeds, every beat-2 snare is late and every beat-4 snare is on the grid (test `backlog.cap_0477a.ac03_lofi_late_beat2_snare`).
- **SC-004**: The other presets' seed-1 outputs keep their recorded hashes.

## Assumptions

- "A roll of 32nd notes or triplets" is met with 32nd notes (8 per beat); triplets are not used.
- "Slightly late" is a 32nd of a beat (15 ticks at 480 per beat, about 25 ms at the preset's 74 BPM), a common lazy-snare offset well under a sixteenth.
- The change applies to the presets' generated output by default (it is the preset's idiom), not behind a switch; the version note marks it.
- MG-2073 (drums follow the bass, opt-in) changes kicks only and runs earlier in the pipeline; the two steps touch hi-hats and snares only, so they do not conflict.
- MCP and studio routes that compose from a preset get the same steps, because they share the pipeline.
