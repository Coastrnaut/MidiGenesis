# Feature Specification: Rhythm guide, swing and kick/bass accents

**Feature Branch**: `round8/mg-1063-1067-rhythm` (group G15; spec folder
`specs/1063-mg-1063-rhythm-guide-swing-accents`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1063 (Round 8, handle F18-a slice 1, group G15, wave 3). Plan entry "MG-1063 — F18-a (slice 1)" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan `round8-master-plan.md` §3.2 (code inspection of
bass_interaction / rhythm_arrangement / song.cpp), §3.3 POP-02, §R8F18 and §6 "F18 acceptance references"
(R8F18-AC01 swing, AC02 accent relationship, AC05 energy/space). Predecessors MG-1010 (musical baseline), MG-1037
(independent SMF oracle), MG-1044 (kit attempt records, soft: paired DEV-X1 run), MG-1054 (finding record). Later id
MG-1068 (recipes) will expose the coordinated flag defined here; it is not a predecessor.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended reversible default (no blocking questions); recorded as lead-reviewable
decisions in the commit.

- Q: Which presets and seeds pin the default byte identity? → A: synthwave, progressive_trance, techno, jazz and
  progressive_rock (every built-in preset with both Drums and Bass roles and distinct grooves), seeds 1 and 7; the
  hashes are SHA-256 of the product SMF bytes, captured on this branch before any product change.
- Q: Which pitch does a shared-accent bass note take? → A: The chord root nearest the previous bass pitch inside the
  register (first note: nearest the lower third of the register); complementary notes take a chord tone within 7
  semitones of the previous pitch (the existing bass-interaction rules), so pitch choice reuses existing rules.
- Q: Does groove still apply to the coordinated bass? → A: Yes, the preset groove applies to both tracks as before
  (it moves equal onsets equally); only bass timing humanization is switched off, and the test checks the final events.
- Q: Which random stream does the guided bass use? → A: The same per-track, per-section substream the role's engine
  would receive (`<track name>#<section index>`), so a coordinated song is reproducible from the seed and the
  default route's streams are untouched.
- Q: Is a guide's lifetime longer than one call? → A: No. A guide is built and consumed inside one synchronous call;
  it is a value copy (no reference into the composition), so no dangling view can survive.

## User Scenarios & Testing *(mandatory)*

The users are a person building a pop song who wants the bass to lock with the kick drum, the later loop-to-song
composer (MG-1066) and recipes (MG-1068) that call the coordinated route, and independent music QA who checks the
actual final MIDI events.

### User Story 1 - Bass follows the actual kick drum (Priority: P1)

A person generates drums and wants a bass line that hits with the real kick accents and fills the spaces between them,
not a line built from an invented guide melody.

**Why this priority**: the master plan's code inspection found no real cross-role drum coupling; POP-02 needs it.

**Independent Test**: build a kick pattern by hand (known onsets and accents over 2 bars at 480 PPQ), run the guided
bass, and compare every bass onset with a hand table of shared and complementary positions.

**Acceptance Scenarios**:

1. **Given** a hand kick pattern with accents on beats 1 and 3 of each 4/4 bar and the default controls, **When** the
   guided bass runs, **Then** a bass onset sits exactly on every accented kick onset (shared accents), at least one
   bass onset sits on an off-beat eighth with no kick (complementary), and the bass onset set is not identical to the
   kick onset set (R8F18-AC02).
2. **Given** the same pattern with one kick moved 1 tick later than the planted bass accent, **When** the relationship
   diagnostic runs over the two tracks, **Then** it reports one `rhythm.accent_displaced` finding naming the bar,
   beat and tick distance (R8F18-AC02 negative).
3. **Given** one changed kick onset in the guide (bar 2 beat 2 added), **When** the guided bass reruns with the same
   seed, **Then** only bass events in that bar change and a shared bass onset appears at the added kick
   (local response, not a global shift).
4. **Given** an empty guide, a guide onset outside the span, a negative tick or a guide over a span shorter than two
   bars, **When** the guided bass runs, **Then** it refuses with a named error (`rhythm_guide.empty`,
   `rhythm_guide.bad_tick`, `bass_interaction.infeasible`) and returns no notes.

---

### User Story 2 - Deterministic swing of eighth-note pairs (Priority: P1)

A person asks for swung eighths and wants the off-beat eighth of each pair delayed by an exact, predictable amount
with downbeats untouched.

**Why this priority**: AC01 is a hand-tick check; swing is the simplest shared timing primitive for the later slices.

**Independent Test**: a hand tick table at 480 PPQ (straight eighths, ratio 2/3 and 0.6) compared with the output.

**Acceptance Scenarios**:

1. **Given** eighth notes at ticks 0, 240, 480, 720 (480 PPQ, 4/4) and swing ratio 2/3, **When** swing is applied,
   **Then** the onsets are 0, 320, 480, 800, durations keep each note's end where that end is after the new start,
   and no tick is negative (R8F18-AC01).
2. **Given** a ratio outside 0.5..0.75 or a note with a negative start, **When** swing is applied, **Then** it
   refuses (`rhythm.swing_ratio`, `rhythm.bad_tick`) and returns no notes.
3. **Given** a conversion that uses the wrong beat length (ticks per eighth taken as the beat), **When** its output is
   compared with the hand table, **Then** the comparison fails (the test plants this wrong conversion as a negative).

---

### User Story 3 - Energy and space change the bass in observable ways (Priority: P2)

A person compares a restrained and a driving bass over the same region and seed.

**Why this priority**: AC05; it gives the person two explicit, comparable alternatives.

**Independent Test**: run the guided bass twice on the same guide and seed with (energy 0.2, space 0.6) and
(energy 0.9, space 0.0); compare note counts and mean velocity; check tempo map and the kick notes are unchanged.

**Acceptance Scenarios**:

1. **Given** the same guide, region and seed, **When** the two controls run, **Then** the driving bass has strictly
   more onsets and a higher mean velocity than the restrained bass (R8F18-AC05).
2. **Given** either run, **When** the result is compared with the input composition, **Then** the tempo map, the
   meter, the drum notes and every note outside the bass track are byte-identical (no silent tempo or protected edit).

---

### User Story 4 - Opt-in coordinated song route; default unchanged (Priority: P1)

A song engine caller sets an explicit coordinated flag; drums are generated before bass and the bass is guided by the
actual kick. Callers that do not set the flag get exactly today's output.

**Why this priority**: compatibility with every existing seed and golden is a hard rule.

**Independent Test**: compose with fixed seeds and presets with the flag absent and compare SMF hashes with hashes
pinned from the build before this feature; compose with the flag set and check the final (post groove/humanize)
events: every shared bass accent onset equals a final kick onset.

**Acceptance Scenarios**:

1. **Given** five presets with drums and bass and seeds 1 and 7, **When** composeSong runs without the flag,
   **Then** every output hashes to the value pinned before the change (presets synthwave, progressive_trance, techno,
   jazz, progressive_rock).
2. **Given** the synthwave preset with the flag set, **When** composeSong runs, **Then** each section with drums and
   bass has a bass track whose final onsets include every final accented kick onset of that section, the track order
   and names are unchanged, and the report names the coordinated route.
3. **Given** the flag set and a section in which the drums are absent (energy below the drum role's threshold),
   **When** composeSong runs, **Then** that section's bass uses the role's normal engine and the report says so
   (documented fallback, never silent).
4. **Given** the flag set twice with the same seed, **When** composeSong runs, **Then** both outputs are
   byte-identical.

### Edge Cases

- Kick on the last tick of the span: the shared bass note is clipped to the span end, duration at least 1 tick.
- Two kick onsets closer than a sixteenth: both are shared accents; bass duration ends at the next onset (no overlap).
- Non-4/4 meters (3/4, 6/8): beats come from the time map; complementary offbeats are the half-beat positions.
- A guide built from a track with no kick pitch (35 or 36): `rhythm_guide.empty`.
- Swing on notes already off the eighth grid: unchanged (only exact off-beat eighth onsets move).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST provide an immutable rhythm guide: role name, half-open absolute tick span
  [start, end), and a sorted list of onsets (tick, velocity, accent flag) taken from the GM kick pitches 35 and 36 of
  given notes; an onset is an accent when it falls exactly on a beat of the time map or its velocity is at least 100.
- **FR-002**: Building a guide MUST refuse an empty span or an end before the start (`rhythm_guide.bad_span`), a
  negative tick (`rhythm_guide.bad_tick`) and a source with no kick note starting inside the span
  (`rhythm_guide.empty`). The guided bass MUST refuse a guide whose span differs from the strategy input's span
  (`rhythm_guide.span_mismatch`), controls outside 0..1 (`rhythm_guide.bad_control`), and fewer than two bars or a
  register under 15 semitones (`bass_interaction.infeasible`, the existing bass-interaction rule).
- **FR-003**: The system MUST provide a guided bass operation, `bi_kick_guided` version 1, reading only the guide and
  the strategy input (chords, key, register, span); it places a chord-root bass onset on every accented kick onset,
  keeps non-accented kick onsets as shared onsets with probability (1 - space), and adds complementary bass onsets on
  off-beat eighth positions without a kick, round(energy x free positions) per bar, at least one per bar when
  energy > 0 and a free position exists. A free position is a tick half a beat after a beat start, inside the span,
  with no guide onset at exactly that tick; the chosen ones are drawn by a seeded shuffle. Shared notes take the
  chord-root rule and velocity 100 on a bar downbeat, else 92, plus round(10 x (energy - 0.5)); complementary notes take the chord-tone rule
  (Clarifications) and velocity 70 + round(20 x energy). Each note lasts until the next bass onset or the span end,
  capped at one beat for shared and half a beat for complementary notes, at least 1 tick.
- **FR-004**: The guided bass MUST be deterministic for the same guide, input, controls and seed (in the song route it
  draws from the role's own `<track name>#<section index>` substream); it MUST NOT read or
  modify any other track, the tempo map or the meter.
- **FR-005**: Energy (0..1, default 0.5) and space (0..1, default 0.25) MUST be explicit controls; values outside 0..1
  are refused (`rhythm_guide.bad_control`). Higher energy raises complementary density (FR-003 count) and
  complementary velocity (FR-003 formula); higher space removes more non-accented shared onsets.
- **FR-006**: The relationship diagnostic MUST report, for a kick and a bass note list over a span: shared onsets,
  complementary bass onsets, `rhythm.accent_displaced` findings (an accented kick with a bass onset 1..(half beat - 1)
  ticks away and none exactly on it) and `rhythm.identical_rhythm` (advisory) when the two onset sets are equal; each
  finding uses the MG-1054 finding record (code, severity, location bar/beat/tick).
- **FR-007**: The system MUST provide swing of eighth-note pairs: an onset exactly half a beat after a beat start moves
  to beat start + round(beat x ratio), ratio in [0.5, 0.75]; other onsets are unchanged; a moved note keeps its end
  when the end is after the new start, else keeps its duration; refusals as in User Story 2.
- **FR-008**: The song engine request MUST gain an explicit coordinated flag (default off). With the flag off the
  engine MUST take the exact existing route (role order, random substreams, errors and output bytes).
- **FR-009**: With the flag on, the engine MUST generate the Drums role before the Bass role (track order in the
  output unchanged), build a guide per section from the generated drum notes, run the guided bass for that section,
  and fall back to the role's engine with a report note when the guide is refused.
- **FR-010**: With the flag on, groove and humanization MUST NOT defeat the relationship: bass timing humanization is
  off for the coordinated bass (velocity and gate humanization stay), and the final events MUST satisfy that every
  shared bass onset equals a final kick onset; the report records `coordinated kick-bass route`.
- **FR-011**: The existing six bass interaction strategies, their ids and outputs MUST stay unchanged; the guided
  operation is not added to the general strategy registry in this slice (it needs a guide no registry caller has).

### Key Entities

- **Rhythm guide**: role, span, onsets (tick, velocity, accent); read-only for one synchronous operation.
- **Guided bass controls**: energy, space, seed.
- **Relationship report**: shared, complementary, displaced findings, identical flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of hand-table swing cases match tick for tick, and the planted wrong conversion is caught
  (evidence: `core.rhythm_guide` ctest log, swing section).
- **SC-002**: On the hand kick fixture, 100% of accented kick onsets have a bass onset at the same tick, and the bass
  onset set differs from the kick onset set; the planted displaced accent produces exactly one displaced finding
  (evidence: `core.rhythm_guide`, relationship section; the paired kick/bass SMF hashes are printed in the log).
- **SC-003**: The driving control yields strictly more bass onsets and a higher mean velocity than the restrained
  control on the same guide and seed, with 0 changes outside the bass (evidence: `core.rhythm_guide`).
- **SC-004**: 10 of 10 pinned default compositions (5 presets x 2 seeds) are byte-identical to the pre-change hashes
  (evidence: `core.rhythm_guide`, parity section).
- **SC-005**: In the coordinated synthwave song, 100% of shared bass onsets coincide with a final kick onset
  (evidence: `core.rhythm_guide`, coordinated section).

## Assumptions

- Accent rule (beat onset or velocity >= 100) is a documented default; later recipes may pass explicit accents.
- The coordinated flag lives on the song request; MG-1068 recipes set it. Listening and paired owner feedback
  (POP-06) are outside this slice; the paired MIDI here is technical evidence only, with no preference claim.
- Tests use in-memory compositions and the product SMF writer plus SHA-256; no provider, network or holdout input.
