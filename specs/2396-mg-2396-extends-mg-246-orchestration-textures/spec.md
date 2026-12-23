# Feature Specification: Intentional same-register blend in the register diagnosis (MG-2396)

**Feature Branch**: `feat/r7-g135-roles`
**Created**: 2026-12-22
**Status**: Draft
**Extends**: MG-246 orchestration textures (passed). Ledger AC-1: "allow intentional same register blend @ cli-diagnose-output".

## Input terms

- **Register collision**: two notes on two different pitched tracks that sound at the same time and are at most 2 semitones
  apart (the same rule as the existing metric `arrangement.register_collisions`).
- **Blend declaration**: a statement that two named pitched tracks share a register on purpose (a unison or doubled layer
  of a texture), for every bar or for an inclusive 1-based bar range.
- **Finding**: one line of the diagnosis for one track pair in one bar: a register collision (warning) or an intentional
  blend (info, naming the declaration that allows it).

## Clarifications

### Session 2026-12-22

- Q: How does a declaration name its tracks? → A: By exact track name (case-sensitive); a name shared by two tracks is refused as ambiguous.
- Q: Does a blend change the 2-semitone collision rule (for example allow only unisons)? → A: No; a blend allows every collision of its pair in its bars, whatever the interval within 2 semitones.
- Q: What is the shape of a declaration list? → A: A list of objects `{"tracks":[a,b]}` with optional `"bars":[first,last]` (1-based, inclusive).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A declared blend is not reported as a fault (Priority: P1)

A musician layers strings and lead in unison in bars 3-4 on purpose. The diagnosis shows those bars as an intentional blend
instead of a register collision, and still flags any collision the declaration does not cover.

**Why this priority**: this is the acceptance item; without it every doubling is reported as a fault.

**Independent Test**: a planted song with a declared blend in bars 3-4 and collisions in bars 2, 3 and 5.

**Acceptance Scenarios**:

1. **Given** strings and lead collide in bars 3 and 4 and a blend of those two tracks covers bars 3-4, **When** the song is
   diagnosed, **Then** bars 3 and 4 show an intentional blend naming the declaration, at info level.
2. **Given** the same two tracks also collide in bar 5, **When** diagnosed, **Then** bar 5 shows a register collision
   (warning): a blend covers only its bars.
3. **Given** a third track (bass) collides with lead in bar 3, **When** diagnosed, **Then** that pair in bar 3 shows a
   register collision: a blend covers only its two tracks.
4. **Given** a declaration with no bar range, **When** diagnosed, **Then** every collision of that pair in every bar shows as
   an intentional blend.
5. **Given** the declaration names the tracks in the other order, **When** diagnosed, **Then** the result is the same.

---

### User Story 2 - Without declarations nothing changes (Priority: P1)

A song or stored project with no blend declaration is diagnosed as before: every collision is flagged, and the number of
notes involved equals the count the existing metric reports. The metric value itself never changes.

**Independent Test**: the planted song with no declarations; compare the involved-note count with the metric's.

**Acceptance Scenarios**:

1. **Given** no declarations, **When** diagnosed, **Then** every finding is a register collision and the number of distinct
   notes in them equals the metric's involved-note count.
2. **Given** declarations, **When** the metric is computed, **Then** its value is the same as without them.

---

### User Story 3 - Wrong diagnoses and bad declarations are rejected (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a planted diagnosis that ignores declarations (the passed MG-246 behaviour), one that allows a blend outside its
   bars, and one that extends a blend to a third track, **When** each is judged by the same oracle as the product, **Then**
   each fails and the test prints which planted fault it caught.
2. **Given** a declaration naming an unknown track, the same track twice, a bar range with start above end or below 1, or a
   malformed list, **When** parsed, **Then** it is refused with a named error.

### Edge Cases

- A song with fewer than two pitched tracks has no findings.
- Drum (unpitched) tracks are never part of a collision, as in the metric.
- A collision is placed in the bar where the later of the two notes starts; a pair with several collisions in one bar gives
  one finding with its note count.
- Two declarations for the same pair: a bar is a blend when any of them covers it; the finding names the first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The diagnosis MUST find register collisions with the same rule as `arrangement.register_collisions`.
- **FR-002**: It MUST give one finding per colliding track pair and bar, ordered by bar, then by the pair's track order in
  the song, with the bar (1-based, song meter), the two track names, the notes involved and the status.
- **FR-003**: A collision MUST be shown as an intentional blend only when a declaration names both of its tracks (either
  order) and covers its bar; otherwise it is a register collision.
- **FR-004**: With no declarations every finding MUST be a register collision, and the distinct notes in the findings MUST
  equal the metric's involved-note count (old route).
- **FR-005**: The metric value MUST NOT change; no metric is added or altered.
- **FR-006**: Declarations (`{"tracks":[a,b]}`, optional `"bars":[first,last]`) MUST be refused with named errors for an
  unknown, unpitched or ambiguous (shared) track name, one track named twice, a bad bar range and malformed input.
- **FR-007**: The result MUST be a JSON object with schema `mg.register_blend_diagnosis/1`, counts of collisions and blends,
  and one text line per finding: `bar <n>: <a> and <b> collide in register (<k> notes)` or
  `bar <n>: <a> and <b> blend in register on purpose (<k> notes, declaration <i>)`.
- **FR-008**: The diagnosis MUST be read only: the song is unchanged.
- **FR-009**: A test MUST pass on the product and reject three planted diagnoses: declarations ignored, blend outside its
  bars, blend extended to a third track.

### Key Entities

- **Blend declaration**: track a, track b, optional first and last bar.
- **Finding**: bar, track a, track b, note ids, status (collision or blend), declaration index for a blend.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted song, 100% of declared collisions show as blends and 100% of undeclared ones as collisions.
- **SC-002**: With no declarations the involved-note count equals the metric's on the planted song.
- **SC-003**: All 3 planted wrong diagnoses are rejected.
- **SC-004**: The song is byte-identical before and after the diagnosis.

## Assumptions

- The declarations come from the caller (the texture's own layer list or the person); this feature does not change how
  MG-246 strategies generate notes.
- Showing the diagnosis through a CLI command and in the studio is a later split; this feature delivers the diagnosis and
  its text output.
