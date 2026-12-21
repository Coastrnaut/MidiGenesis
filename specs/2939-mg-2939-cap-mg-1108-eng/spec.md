# Feature Specification: Minor mode on unseen minor plans (MG-2939)

**Feature Branch**: `feat/g-engines-6`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-2939, capability MG-1108 (plan-to-MGL realisation keeps the declared mode), ask CX015-0210: "Test minor
mode realisation on unseen minor plans with explicit borrowed/harmonic notes vs interval-vague drones; allow tonic-only
mode-unknown when third weak. For a seed-ranked pool request same seed range and inspect." Oracle: pass when this holds;
a planted run where it does not must be rejected.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: When does a raised note count as "under a chord that asks for it"? → A: When a chord of the realised song that contains the note's pitch class sounds at the note's onset (the song's own chord map, compiled from the plan's harmony).
- Q: Is the refinement arm (A1) covered too? → A: No. A2 only, the plain plan-to-MGL realisation; A1 adds a fitness search that may move notes and is listed as a follow-up.
- Q: How large is the seed pool? → A: Seeds 1..6 for every plan, ranked by the offline fitness the benchmark already uses.
- Q: A diatonic plan i VI III VII sounds only natural-minor notes but the notes-only estimate reads the relative major (measured: Eb major for C minor on all six seeds). Is that a realisation failure to fix here? → A: No. The notes keep the declared pitch-class set; the reading is the estimator's relative-major case (FB-029 scope, as MG-1108 decided). That plan stays in the fixture as a recorded limitation under its own rule `diatonic_pitch_set` and is reported to the lead; the diatonic plan of User Story 1 is the tonic-framed i iv v i.
- Q: Which product entry point realises a plan? → A: The A2 realisation itself, made callable for a plan (today it is reachable only from a prompt); its behaviour does not change.

## What already exists (MG-1108, MG-1054)

- `cli.r6_lab_arm_minor_mode` proves the plan-to-MGL arms A1 and A2 keep D minor for one tuning prompt (P001, seed 2026).
- The notes-only key verdict (MG-1054) already returns `ambiguous` with reason `third_poor` and a tonic-only reading
  ("D undecided") when the third carries less than 5% of the weight.
- Nothing checks other minor plans, plans whose chords ask for a raised degree, drones without a third, or a seed pool.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Raised degrees only where the plan's chords ask (Priority: P1)

A researcher realises minor plans that were never used for tuning. When a plan's chords ask for a raised degree (the major
dominant of harmonic minor, a borrowed major subdominant), that degree sounds under those chords and almost nowhere else;
the rest of the song stays in the declared minor key.

**Why this priority**: MG-1108 fixed one prompt; the claim "keeps the declared mode" needs unseen plans with real chords.

**Independent Test**: realise each committed plan over its seed range and measure, per song, the duration share of each
raised degree outside the chords that contain it.

**Acceptance Scenarios**:

1. **Given** a minor plan whose sections use i iv V i, **When** it is realised, **Then** the raised seventh sounds (share of
   pitched duration above 0) and its share outside V chords is below 1%; the notes-only verdict is `met` for the declared
   key.
2. **Given** a minor plan whose sections use i IV bVII i (borrowed major subdominant), **When** it is realised, **Then** the
   raised sixth sounds and its share outside IV chords is below 1%; the notes-only verdict is `met`.
3. **Given** a minor plan whose chords are all diatonic and tonic-framed (i iv v i), **When** it is realised, **Then** the
   raised third, sixth and seventh each have a share below 1% and the verdict is `met`.
4. **Given** the diatonic plan i VI III VII (recorded limitation), **When** it is realised, **Then** every raised share is
   below 1% and the verdict is `met` or reads the relative major; any other reading fails.

---

### User Story 2 - Drones without a third may stay undecided, never wrong (Priority: P1)

A plan built from drones and open fifths has almost no third. Its key reading may name the tonic only, with the mode
undecided; it must never read as the other mode.

**Why this priority**: the ask allows "tonic-only mode-unknown when third weak"; a wrong mode is still a failure.

**Independent Test**: realise the drone plan; accept `met`, or `ambiguous` with reason `third_poor` and the declared tonic;
refuse every other verdict.

**Acceptance Scenarios**:

1. **Given** a minor drone plan, **When** it is realised, **Then** the verdict is `met`, or `ambiguous`/`third_poor` with the
   declared tonic, and the raised third's share is below 1%.
2. **Given** the same plan with a planted major third added, **When** it is checked, **Then** it is rejected.

### User Story 3 - A seed-ranked pool is reproducible (Priority: P2)

A researcher asks for a pool of candidates over a seed range, ranked by the offline fitness. Asking again for the same seed
range gives the same pool, the same ranking and the same songs.

**Independent Test**: run the pool twice over the same seeds and compare seeds, fitness, rank and song hashes.

**Acceptance Scenarios**:

1. **Given** a plan and seeds 1..6, **When** the pool is built twice, **Then** the ranked list (seed, fitness, song hash) is
   identical, and every member satisfies the plan's mode rule above.
2. **Given** a pool built over a different seed range, **When** it is compared with the first, **Then** the comparison reports
   a difference (the inspection is not blind).

### Edge Cases

- A plan whose roman numeral does not parse: the realisation error fails the run, naming the plan.
- A song with no pitched note: the verdict is `not_estimable` and the plan fails (a minor plan must sound).
- A raised degree that is also diatonic in the declared mode (none for natural minor): not applicable; plans use natural
  minor.
- Ties in fitness: ranked by seed, ascending.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A committed fixture lists at least five synthetic minor plans (harmonic, borrowed, diatonic, the recorded
  relative-major limitation, drone), each with
  key, tempo, sections with harmony (none for the drone), tracks with engines, the expected rule and a seed range; none
  is a tuning or holdout prompt.
- **FR-002**: Each plan is realised through the product's plan-to-MGL path (the A2 realisation), never a copy of it.
- **FR-003**: For each song the check computes the duration share of the raised third, sixth and seventh, overall and
  outside the chords that contain them, and the notes-only key verdict.
- **FR-004**: Rules: `raised_where_asked` (named degree present, outside share < 0.01, verdict met), `diatonic_minor` (every
  raised share < 0.01, verdict met), `tonic_only_allowed` (raised third share < 0.01; verdict met, or ambiguous with reason
  third_poor and the declared tonic), `diatonic_pitch_set` (every raised share < 0.01; verdict met, or violated reading the
  relative major, tonic + 3 major).
- **FR-005**: The seed pool ranks seeds by offline fitness (descending, ties by seed); two builds over one range must be
  identical; a build over another range must differ.
- **FR-006**: Planted runs are rejected: a raised seventh added outside V, a major third added to the drone song, a verdict
  reading the other mode, a reordered pool (and, for `diatonic_pitch_set`, a reading other than the relative major).
- **FR-007**: The check runs as CTest `core.r6_minor_mode_unseen`, Qt-free, offline, under two minutes; no generated song or
  golden changes.

### Key Entities

- **Minor plan fixture**: id, plan (the song plan JSON), rule, raised degree asked (for `raised_where_asked`), seeds.
- **Song measure**: seed, raised shares (overall and outside), verdict status, reason, realised tonic, fitness, song hash.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of the songs of the five plans over their seed ranges satisfy their rule.
- **SC-002**: All four planted runs are rejected.
- **SC-003**: Two pool builds over one seed range agree on 100% of their entries.
- **SC-004**: No existing golden or generated song changes (byte-identical files).

## Assumptions

- "Unseen" means plans written for this test, not taken from the tuning or holdout prompt sets.
- The 1% share is the MG-1108 acceptance threshold; the 5% third-share rule is MG-1054's and is not changed.
- Plans use natural minor (aeolian) as the declared scale.
