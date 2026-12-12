# Feature Specification: Read-only region context with harmonic and rhythm joins

**Feature Branch**: `round8/mg-1059-1071-regen` (group G14; spec folder
`specs/1061-mg-1061-read-only-regioncontext-harmonic-rhythm`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1061 (Round 8, handle F15-a, group G14, wave 3). Plan entry "MG-1061 — F15-a" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan §R8F15 ("Read minimal neighboring phrase/motif,
harmony and other role onsets, preserve identical locks and resource policy as B. Use current generator family, no
elaborate search. Define boundary and empty-context/conflict behavior") and §6 R8F15-AC01 (harmonic join), AC02
(rhythm join), AC04 (empty context). Files: a new region-context header and source in the generators library and
`tests/core_standalone/region_context_check.cpp`. Predecessor MG-1060 (and through it MG-1059's scope, protected-note
and collision rules, which stay identical in both arms). Draft predecessor MG-1063 (rhythm guide in `math.h`, later id):
this feature does not depend on it. MG-1062 (motif continuity, constraint conflict, fair two-arm comparison through the
kit) builds on this feature; motif continuity and the registered fair comparison are out of scope here.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: How does a caller ask for the context arm? → A: Through an option on the regeneration request, off by default; only
  the core function and tests use it in this feature. Studio, CLI and MCP entry points stay unchanged; MG-1062 registers
  the two arms as kit operations.
- Q: What is "the last beat of the scope" in a song with metre changes? → A: The final beat of the time signature
  sounding at the scope end, one beat being 4 x PPQ / denominator ticks (so a beat is an eighth note in 6/8).
- Q: Which notes count as a crossing pickup for the entry rule and the rhythm diagnostic? → A: Notes of the regenerated
  track that start inside the before-window and end after the scope start; notes of other tracks never count as the
  pickup (they count only as other-role onsets).
- Q: Is the join diagnostic tied to a regeneration call, or can it be computed for any song and scope? → A: It is a
  separate read-only function of (song, scope, regenerated track), so it measures basic, context and hand-made results
  the same way, which MG-1062's fair comparison needs.
- Q: Does the context arm change any note other than the first entry timing and the last note's pitch? → A: No. The
  basic notes are generated first with the same seed; the context arm only drops or delays fresh notes that start
  before the pickup ends (delay to the pickup end when at least 30 ticks remain before the next fresh onset, else drop)
  and retargets the last note's pitch; every change is counted in the report.

## User Scenarios & Testing *(mandatory)*

The users are a person who regenerates a few bars and wants them to connect to what comes before and after, and the
later comparison work (MG-1062) that needs a basic arm and a context arm differing only in the context.

### User Story 1 - The regenerated bars lead into the cadence that follows (Priority: P1)

A song has locked chords G7 (bar 8) then C (bar 9), and the person regenerates the lead in bars 5-8. The context-aware
regeneration reads the chord after the scope and the last note before it; the diagnostic says whether the last
regenerated note prepares the next chord and whether the note after the scope resolves it (R8F15-AC01).

**Why this priority**: a phrase that ignores the cadence after it is the most audible join fault.

**Independent Test**: same song, scope, seed and strategy in two arms (basic and context); compare locks and outside
events in both arms (identical to the base), and compare the join diagnostic of each arm with a hand-written expected
boundary (expected chord tones of G7 and C, expected first/last in-scope note positions).

**Acceptance Scenarios**:

1. **Given** locked chords G7 at bar 8 and C at bar 9 and a lead note after the scope, **When** the lead is regenerated in
   bars 5-8 in the basic arm and in the context arm with the same seed, **Then** both arms keep every lock and every
   outside event identical to the base (MG-1059 rules), and both results carry a harmonic join diagnostic.
2. **Given** the context arm, **When** the last regenerated note sounds at the scope end, **Then** its pitch class is a
   chord tone of the chord sounding at that note's onset (G7) and the diagnostic reports `prepared` with the measured
   interval to the first note after the scope.
3. **Given** the basic arm, **When** its diagnostic is computed, **Then** it is reported with the same fields (prepared
   or not, interval) and no arm is declared better (negative: no assumption that context wins).

---

### User Story 2 - The regenerated bars enter after a pickup and land on the fixed accent (Priority: P1)

The bar before the scope ends with a syncopated pickup (a note on the "and" of beat 4) and the bar after starts with a
fixed accent on beat 1 (a locked drum hit and bass note). The person regenerates bars 5-8 (R8F15-AC02).

**Independent Test**: paired event records (onset, duration, pitch per note around both boundaries) for both arms and a
hand-written expected tick table of the pickup and the accent.

**Acceptance Scenarios**:

1. **Given** the pickup note sounding into the scope start, **When** the context arm regenerates, **Then** no fresh note
   starts before the pickup note ends (the entry waits for the pickup), and the diagnostic reports the entry offset in
   ticks from the scope start.
2. **Given** the fixed accent at the scope end, **When** either arm regenerates, **Then** no fresh note sounds past the
   accent tick (MG-1059 clip rule), and the diagnostic reports whether the other roles' accent tick at the scope end
   is approached by a regenerated onset within the last beat (lead-in) and the distance in ticks.
3. **Given** an intentional contrast (the person asks for the basic arm), **When** its entry overlaps the pickup,
   **Then** it is allowed and reported, not refused (negative: intentional contrast allowed).

---

### User Story 3 - No neighbour, no invented context (Priority: P1)

The scope starts at bar 1, or ends at the song end, or the track has no notes and no chords around the scope
(R8F15-AC04).

**Independent Test**: three negative fixtures (song start, song end, empty neighbourhood); the context reports each
missing side as unavailable and reading never goes outside the song.

**Acceptance Scenarios**:

1. **Given** a scope starting at bar 1, **When** the context is built, **Then** the "before" side is `unavailable` with
   reason `song_start`, nothing before tick 0 is read, and no previous note or chord is invented.
2. **Given** a scope ending at or after the last event, **When** the context is built, **Then** the "after" side is
   `unavailable` with reason `song_end`.
3. **Given** no chord and no note within the context window on either side, **When** the context arm regenerates,
   **Then** the result equals the basic arm's result byte for byte (declared fallback), each side reports reason `empty_window`, the result is
   marked `context_unavailable`, and the same lock rules hold.

### Edge Cases

- The context window is one bar before and one bar after the scope; material further away is not read.
- Several chords in the window: the chord sounding at the scope start (before side) and at the scope end tick (after
  side) are used; a chord starting exactly at the scope end is the after-side chord.
- Drums tracks: harmonic context is not applied (no pitch targets); rhythm context is.
- The note after the scope is on a different track than the regenerated one: the harmonic join uses the regenerated
  track's own next note when present, else reports `no_following_note`.
- Locked chords and unlocked chords are read the same way; the context never changes either.
- A context-arm pitch target that would leave the track's range or collide with a retained note: the target is not
  applied for that note, the result keeps the basic note and the diagnostic reports `target_skipped`.
- A meter or tempo change inside the window: bar and beat lengths are taken from the time map at each position (the
  bar before the scope uses the meter at its own start); tempo does not affect tick rules.
- A scope shorter than one beat: the final-beat retarget applies to the last in-scope note only if its onset is in the
  scope; the pickup rule is unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001 (read-only context)**: The region context MUST be built from a song and an MG-1059 scope without modifying
  the song, and MUST read only the window of one bar before the scope start and one bar after the scope end (clamped
  to the song). It contains, per side: the chord sounding at the boundary, the regenerated track's nearest note, the
  onsets of other tracks inside the window, and availability (`available`, or `unavailable` with reason `song_start`,
  `song_end` or `empty_window`).
- **FR-002 (two arms, one rule set)**: The basic arm is today's regeneration (MG-1059). The context arm MUST use the
  same strategy, seed, scope, protected notes and collision rules, and differ only by applying the context: (a) a fresh
  note that starts before a crossing pickup of the same track ends is delayed to the pickup end when at least 30 ticks
  remain before the next fresh onset, else dropped (counted in the report); (b) the last fresh note's pitch is
  moved to the nearest chord tone (ties to the lower pitch) of the chord sounding at its onset when it starts in the
  last beat of the scope (the final beat of the metre sounding at the scope end, 4 x PPQ / denominator ticks), inside the track's range and free of collisions; (c) when both sides are unavailable or
  empty, the context arm returns the basic result unchanged and marks it `context_unavailable`.
- **FR-003 (harmonic join diagnostic)**: As a separate read-only function of (song, scope, regenerated track), for
  any result, the diagnostic MUST report the chord at the scope end, the last
  in-scope note (onset, pitch), whether its pitch class is a chord tone of the chord sounding at its onset
  (`prepared`), the next note after the scope on the same track, whether that note is a chord tone of its chord
  (`resolved`), and the interval in semitones between the two; missing items are reported as `no_following_note` or
  `no_chord`.
- **FR-004 (rhythm join diagnostic)**: For any result, the diagnostic MUST report the entry offset (first in-scope onset
  minus scope start, in ticks), whether it overlaps a crossing pickup (`overlaps_pickup`), the accent tick at the scope
  end (the earliest onset at or after the scope end on any other track within one beat), and the distance from the
  last in-scope onset to that accent.
- **FR-005 (no claim)**: Diagnostics MUST be descriptive: they carry no score, ranking or winner between arms.
- **FR-006 (determinism and parity)**: Both arms MUST be deterministic for equal inputs; with the context mode off, the
  output MUST be byte-identical to MG-1059's regeneration.
- **FR-007 (offline core)**: The context and diagnostics MUST live in the Qt-free core, with no provider, network or
  file access; tests use synthetic in-memory songs.
- **FR-008 (option)**: The context arm MUST be chosen by a request option that is off by default; no studio, CLI or
  MCP entry point changes in this feature.

### Key Entities

- **Region context**: scope, window, before side, after side (chord, nearest note, other-role onsets, availability).
- **Join diagnostic**: harmonic part (FR-003) and rhythm part (FR-004), plus `context_unavailable` when set.
- **Arm**: basic or context, with the shared request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the cadence fixture, both arms keep 100% of locked and outside events identical; the context arm's last
  note is a chord tone of G7 and reported `prepared`; both arms' diagnostics match the hand-written expected values.
- **SC-002**: In the pickup/accent fixture, the context arm's entry offset is at or after the pickup end, no fresh note
  sounds past the accent in either arm, and the paired event table matches the expected tick table.
- **SC-003**: In 3 of 3 empty-context fixtures, the missing side is reported unavailable with the right reason, nothing
  outside the song is read, and the context arm equals the basic arm byte for byte.
- **SC-004**: With context off, 100% of MG-1059's regeneration results are byte-identical to before.

### Evidence

- `core.region_context_standalone` output (`region_context_check: OK` and one line per fixture with the diagnostic
  text of both arms), saved by the implement step as `evidence/region-context-ctest.log` in this feature folder.
- The targeted MG-1059 parity run with the option off (SC-004) in the same log.

## Assumptions

- "Basic vs context-aware regen on the same brief/seed" is run in-process on synthetic songs here; the registered fair
  two-arm comparison with manifests and blinded listening is MG-1062.
- The window of one bar each side is the "minimal neighboring" read of R8F15; it is a fixed constant in this feature.
- Chord tones are the chord's stored pitch classes.
