# Feature Specification: MG-230 Canonic and fugal forms

**Feature Branch**: `worktree-agent-acb49a479a9201542` (spec directory `230-mg-230-canonic-and-fugal-forms`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-230 Canonic and fugal forms: Implement delayed canon, interval canon, diminution canon, augmentation canon, stretto and subject/countersubject exposition. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Six distinct forms with interval/time relationship oracles. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: each answer is a documented, reversible default, not an owner approval. No genuine blockers.

- Q: Which voice ranges do the forms use inside the register [low, high] (mid = (low + high) / 2)? → A: Delayed canon: both voices in [mid - 9, mid + 9]; interval canon: leader [mid - 3, high], follower copies must stay >= low; diminution: leader [low, min(mid + 4, high - 12)] (follower +12); augmentation: leader [max(low + 12, mid - 6), high] (follower -12); stretto and exposition: voice 1 [low + 12, high], voice 2 [low + 5, high - 5], voice 3 [low, high - 12]. Every copied note must fall inside its voice's range.
- Q: How are the voices distinguished in the rendered notes, and how are the voices of existing single-part canons obtained for the oracle comparison? → A: Rendered velocities are 84 (voice 1), 74 (voice 2) and 66 (voice 3); tests read new forms' voices through the public voices interface and check that the notes are exactly their union. For existing strategies the tests split the notes into monophonic voices by an independent first-fit separation (sorted by onset; each note goes to the first voice whose last note has ended), which needs no knowledge of their velocities.
- Q: What rhythm does the leader (and free counterpoint) use? → A: Whole beats of the active metre: each bar is a seeded composition of its beat count into parts of 1 or 2 beats (1, 2 or 3 in six-beat bars); halved durations remain whole ticks because beats are even tick counts.
- Q: How bounded is the search for a leader that fits its own imitation, and what happens when it fails? → A: Free notes are assigned in time order by depth-first search with at most 20,000 nodes per attempt and up to 48 attempts with a fresh rhythm from the same seeded stream (random restarts; first implementation used 200,000 x 12, which spent up to 45 s in Debug on failing deep searches in 6/8); then `canon.infeasible` with the reason.
- Q: Why are stretto entries spaced 0 / -3 / -6 scale steps and not 0 / -3 / -7? (implementation finding, recorded 2026-11-30) → A: With a one-bar entry distance, entries at unequal spacing force the overlapping subject bars to be consonant at two different offsets whose sum is an octave, which leaves only fourths or parallel fifths; the first implementation run found no solution in any seed. Equal spacing makes the constraint identical for every overlapping pair. A reversed second group was dropped for the same reason. Reversible default.
- Q: How do the canons and fugal forms end? → A: Canons: the follower ends exactly at the span end; any leader time after its imitated part is free counterpoint (no extra cadence rule). Stretto and exposition: the last note of the lowest voice is the tonic and every voice's last note is a tonic-triad tone when it is free counterpoint.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Two-voice canons with a chosen time and pitch relationship (Priority: P1)

A composer wants a canon in one part: a leader line imitated by a follower. The follower can enter
after a chosen delay at the same pitch (delayed canon), at another diatonic interval (interval canon),
twice as fast (diminution) or twice as slow (augmentation). The relationship between the two voices
must be exact so that the result is recognisably a canon, and the voices must sound well together.

**Why this priority**: Four of the six forms; the existing catalog only has a canon at the octave, a
mirror canon and a crab canon.

**Independent Test**: For each canon form, read both voices and verify that the follower is exactly the
leader transformed by the declared time ratio, delay and pitch relation, on several keys, metres and seeds.

**Acceptance Scenarios**:

1. **Given** D minor over 8 bars and the delayed canon, **When** it runs, **Then** the follower repeats the leader's notes at the same pitch and duration, shifted by a whole number of beats between one beat and two bars.
2. **Given** the interval canon, **When** it runs, **Then** every follower note is the corresponding leader note moved by the same number of scale steps (not an octave multiple), one or two bars later.
3. **Given** the diminution canon, **When** it runs, **Then** every follower onset and duration is half of the leader's (measured from their entries) and the follower sounds an octave above the leader.
4. **Given** the augmentation canon, **When** it runs, **Then** the follower states the leader's opening subject with onsets and durations doubled, an octave below.

### User Story 2 - Fugal textures: stretto and exposition (Priority: P1)

A composer wants a three-voice fugal texture: either a stretto, where entries of a short subject overlap,
or an exposition where the subject is answered in a second voice while the first voice continues with a
countersubject, followed by a third entry accompanied by the countersubject.

**Independent Test**: Stretto output contains at least three entries of the subject, each starting before
the previous entry has finished; exposition output has subject, answer and third entry in order, and the
countersubject that accompanies the answer accompanies the third entry too.

**Acceptance Scenarios**:

1. **Given** the stretto strategy over 8 bars, **When** it runs, **Then** three voices state the subject (at the same pitch, a fourth lower and a seventh lower: successive diatonic fourths), each entry beginning before the previous one ends.
2. **Given** the exposition strategy over 8 bars, **When** it runs, **Then** voice 2 answers the subject a fourth lower (diatonically) when voice 1 finishes it, voice 1 continues with a countersubject that is not a transposition of the subject, voice 3 enters with the subject an octave lower and voice 2 accompanies it with the countersubject a fifth (four scale steps) lower.

### User Story 3 - Explicit failures (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a register narrower than 24 semitones, **When** any form runs, **Then** it fails with `canon.infeasible`.
2. **Given** fewer than four bars, **When** any form runs, **Then** it fails with `canon.infeasible`.
3. **Given** an unknown form id in the voices interface, **Then** the error is `canon.unknown_strategy`.

### Edge Cases

- Metres 3/4 and 6/8: delays and subject lengths are whole beats or whole bars of the active metre; halved durations stay whole ticks.
- Spans that are not a multiple of the subject group: remaining bars are free counterpoint.
- The search for a leader that fits its own imitation is bounded; exhausting it is a typed failure, never a rule-breaking result.
- Two voices never sound the same pitch at the same time (no unison collisions inside one part).
- Context chords are only read (never modified), including locked chords.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every form MUST expose its voices (2 for canons, 3 for stretto and exposition) as monophonic note lists ordered from first entry; the rendered notes are exactly their union.
- **FR-002 (shared quality)**: All notes are diatonic and inside the register; melodic intervals inside a voice are non-zero, never a tritone and at most a perfect fifth or exactly an octave; each voice's ambitus is at most 16 semitones; at every beat onset every pair of sounding voices forms a consonance (interval classes 0, 3, 4, 7, 8, 9) and no two voices sound the same pitch at any onset; consecutive beat sonorities never form parallel unisons/octaves or fifths for any pair.
- **FR-003**: `cnf_delayed_canon`: follower = leader prefix at the same pitch, delayed by D whole beats with 1 beat <= D <= 2 bars (seeded); follower ends at the span end.
- **FR-004**: `cnf_interval_canon`: follower = leader prefix moved by a constant k scale steps (k seeded from -2, -3, -4, -5: a third to a sixth below), delayed by one or two whole bars; the follower stays below the leader at every beat.
- **FR-005**: `cnf_diminution_canon`: follower = leader with onsets (relative to entry) and durations halved, an octave above; the follower enters at half the span and ends at the span end.
- **FR-006**: `cnf_augmentation_canon`: follower = the leader's subject (first S bars, S = floor(bars/3)) with onsets and durations doubled, an octave below, entering so that it ends at the span end; the leader continues freely after its subject.
- **FR-007**: `cnf_stretto`: three voices; the subject is voice 1's first S bars (S = 2 bars for spans of at least 6 bars, else 1); entries at the same pitch, 3 scale steps lower and 6 scale steps lower (equal spacing, so every overlapping pair of entries has the same interval relationship), each next entry starting d = max(1 beat, floor(S/2) in whole beats) after the previous one, so entries overlap; groups of entries repeat in the same voice order while they fit and the remaining time is free counterpoint; voices are ordered (voice 1 highest) at every beat; the lowest voice's last note is the tonic when it is free counterpoint.
- **FR-008**: `cnf_fugal_exposition`: three voices with subject length L = floor((bars - 1) / 3) bars; voice 1 states the subject on the tonic, voice 2 answers 3 scale steps lower at L while voice 1 plays a countersubject, voice 3 enters 7 scale steps lower at 2L while voice 2 plays the countersubject 4 scale steps lower; the remaining bars close freely with the lowest voice ending on the tonic; voices are ordered at every beat; the countersubject is not a step transposition of the subject.
- **FR-009**: Failures are typed: `canon.infeasible` for register < 24 semitones, fewer than 4 bars, or an exhausted search bound; `canon.unknown_strategy` for an unknown id in the voices interface.
- **FR-010**: Deterministic per seed; the 118 baseline fingerprints and the MG-222..229 catalog fixtures are unchanged; catalog 177 -> 183; core stays Qt-free.

### Key Entities

- **Voice note**: start, duration, pitch.
- **Canonic score**: ordered voices (leader first).

## Success Criteria *(mandatory)*

- **SC-001**: 6 forms x 5 seeds x 4 contexts (D minor 4/4, E major 3/4, D minor 6/8, G major without harmony) satisfy FR-002 and their own interval/time relationship oracle (100%), with at least 3 distinct outputs per 5 seeds.
- **SC-002**: Each form's relationship oracle fails for each of the other five forms and for the existing `canon_at_octave`, `mirror_canon` and `crab_canon` on at least one seed and context.
- **SC-003**: Typed failures for narrow registers, short spans and unknown ids (100%).
- **SC-004**: Catalog 177 -> 183 with no aliases; 118/118 baseline fingerprints unchanged; earlier round-2 fixtures unchanged.

## Assumptions

- Provenance: canon, imitation by augmentation/diminution, stretto and fugal exposition as described in counterpoint pedagogy (Fux 1725 and later textbooks, register source S001). Subjects, rhythms, thresholds and the search are original; no canon, fugue subject or melody is copied; no composer's style is imitated.
- The answer is a diatonic (scale-step) answer, not a tonal answer with mutation; this simplification is documented.
- Non-goals: tonal answers, episodes and full fugues, more than three voices, mensuration canons with other ratios, text setting; existing canon strategies remain unchanged.
