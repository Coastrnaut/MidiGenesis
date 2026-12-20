# Feature Specification: Separate a steady tempo range from an accelerando in the plan (MG-2550)

**Feature Branch**: `feat/g-transport` (group branch; no per-feature branch)

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-2550: rule-8 extension of the passed MG-513 (tempo and meter playback). Source R8-277,
unit CX017-0016: for a steady 120-128 BPM brief vs a deliberate 120-to-128 accelerando, inspect successive tempo events
and listen for timing change. AC-1: separate tempo range accelerando @ plan.tempo; test backlog.r8_277.ac01."

**Predecessor**: MG-513 (exact tempo map and musical position for variable tempo; passed). MG-513 plays a song whose
tempo changes exactly, but the offline plan never asks for a change: the prompt reader turns "120-128 bpm" and
"accelerando from 120 to 128 bpm" into the same steady 124 BPM, so a requested accelerando is lost without a word.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a reversible lead default under CLAUDE.md, reported in the agent's summary.

- Q: Must the accelerando word stand next to the range? → A: No; anywhere in the same prompt (prompts are one or two
  sentences, and the first stated tempo already wins). Documented in the tempo grammar note.
- Q: Are the per-bar tempos rounded to whole BPM? → A: No; each bar gets the exact linear value, stored as the tempo
  map stores any tempo (whole microseconds per quarter note), so the first and last bars are exactly the two bounds.
- Q: Which tempo sets the number of bars when the prompt also gives a duration? → A: The start tempo, through the
  existing formula; the song then plays slightly shorter than the stated duration, and nothing else changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An accelerando brief speeds up (Priority: P1)

A musician asks for "a trance track, accelerando from 120 to 128 bpm". The plan records a start tempo of 120 and an end
tempo of 128, the announcement says the song accelerates from 120 to 128 BPM, and the composed song has a tempo change
at every bar, rising from 120 at bar 1 to 128 at the last bar, so each bar is a little shorter than the one before.

**Why this priority**: it is the acceptance (AC-1): the plan must keep a range and an accelerando apart.

**Independent Test**: compose from the accelerando prompt offline and read the song's successive tempo events and bar
lengths.

**Acceptance Scenarios**:

1. **Given** the prompt "trance, accelerando from 120 to 128 bpm", **When** the offline plan and song are made, **Then**
   the plan's tempo is 120 and its end tempo 128, and the song has one tempo event per bar, strictly rising, first 120
   and last 128 BPM.
2. **Given** that song, **When** bar lengths are measured in seconds through the song's tempo map, **Then** every bar
   is shorter than the bar before it.
3. **Given** that plan, **When** the tempo announcement is read, **Then** it names the accelerando and both tempos.

### User Story 2 - A steady range stays steady (Priority: P1)

A musician asks for "a trance track at 120-128 bpm". They mean "somewhere in that range": the song stays at one steady
tempo, the midpoint 124, exactly as before.

**Independent Test**: compose from the range prompt; the song has a single tempo event of 124 BPM, and the plan has no
end tempo.

**Acceptance Scenarios**:

1. **Given** "trance at 120-128 bpm", **When** composed, **Then** there is exactly one tempo (124 BPM) and the plan,
   its JSON and the announcement are unchanged from before this feature.

### Edge Cases

- An accelerando word without a range ("accelerando, 120 bpm"): one steady tempo, as before (no end tempo to reach).
- A range whose bounds would be clamped (outside 40-200 BPM): both bounds are clamped like a single tempo, and the
  announcement says so.
- A one-bar song: the single bar takes the start tempo (nothing to rise across).
- A plan read from JSON with an end tempo outside 40-200 BPM is refused with the plan.tempo_end error; a plan without
  the field is read as before.
- "Ritardando"/slowing down: out of scope; such a prompt behaves as before.
- A falling pair ("accelerando from 128 to 120 bpm") is not a range under the existing grammar (a range needs the
  lower number first and the upper at most twice it), so the prompt reads as before (a steady tempo).
- A plan whose end tempo equals its tempo is a steady plan: one tempo event, no per-bar changes.
- A second stated tempo later in the prompt does not change the decision: only the first stated tempo is used, as
  before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A tempo range stated without an accelerando word MUST keep producing one steady tempo at the range's
  midpoint (unchanged).
- **FR-002**: A tempo range stated in a prompt that also contains an accelerando word (accelerando, accel, accelerating,
  speeding up, speed up; whole words, any case, anywhere in the prompt), when the prompt's first stated tempo is that
  range, MUST produce a start tempo (the first bound) and an end tempo (the second
  bound).
- **FR-003**: The song plan MUST carry the end tempo when there is one; its JSON form gains an optional `tempo_end`
  (40-200 BPM), written only when set and read when present.
- **FR-004**: A song composed from a plan with an end tempo MUST have one tempo event at the start of every bar, the
  tempo of bar b (counted from 0, N bars) being start + (end - start) * b / (N - 1).
- **FR-005**: The tempo announcement MUST say "accelerando" with both tempos when an end tempo is used.
- **FR-006**: Every prompt without an accelerando word, and every plan without an end tempo, MUST give byte-identical
  plans, JSON, announcements and songs to before.
- **FR-007**: Everything runs offline in the GUI-free core.

### Key Entities

- **Song plan**: gains an optional end tempo (BPM).
- **Constraint set**: gains an optional end tempo read from the prompt.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the accelerando prompt, the song has as many tempo events as bars, strictly rising from 120 to 128,
  and 100% of its bars are shorter than the previous bar.
- **SC-002**: For the steady range prompt, the song has exactly 1 tempo event (124 BPM) and its plan JSON equals the
  pre-feature output byte for byte.
- **SC-003**: Test backlog.r8_277.ac01 fails when the accelerando is read as the midpoint again (planted revert).

## Assumptions

- "plan.tempo" in the ledger is the offline plan's tempo (prompt -> plan -> song); model-written plans may also send
  `tempo_end`, but the model instructions are not changed in this feature.
- A linear per-bar step is a fair written-out accelerando; smoother curves are out of scope.
- Only the offline plan path (prompt -> plan -> song, as in `plan`/`compose` with a prompt and the in-app offline
  plan) turns an accelerando into tempo changes. Other readers of the prompt's tempo (for example `generate --prompt`,
  studio briefs and benchmarks) keep the steady midpoint, unchanged.
- Listening is not claimed; timing change is measured through the tempo map (MG-513 exact conversion).
