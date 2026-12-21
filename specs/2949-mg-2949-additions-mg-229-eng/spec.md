# Feature Specification: MG-2949 Every canon form named after MG-229 is proved by its own oracle

**Feature Branch**: `feat/g-engines-7` (spec directory `2949-mg-2949-additions-mg-229-eng`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2949, rule-8 addition to passed MG-229 (full review r8_covered R-IDEA-40404). AC-1: canons (octave, inversion,
crab, delayed unison, at an interval, diminution, augmentation), stretto and fugal exposition are non-goals of MG-229
(MG-229 spec.md:100, deferred to MG-230).

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is a documented, reversible default, not an owner approval.

- Q: Do the oracles compare velocities of leader and follower? → A: No. A pair is matched on start, pitch and duration only; the strategies lower the follower's velocity, but velocity is not part of the canon relationship and the catalogue run may change it.
- Q: In which order are notes paired, so that a leader note is never taken as a follower? → A: Octave and inversion canons: in onset order (a leader always comes before its follower); an unpaired note whose image starts before the span end fails the oracle. Crab canon: every note must find its retrograde among the remaining notes, a note and its image being two distinct notes.
- Q: Which contexts are used? → A: The four valid contexts of MG-230 (D minor 4/4 with the catalogue fixture harmony, E major 3/4, D minor 6/8, G major without harmony), with the registers of MG-230's valid inputs (48..84, 50..86, 45..81, 48..84), 8 bars from bar 0, seeds 1..5.

## Background

MG-229 (counterpoint expansion) left all canonic and fugal forms out of its scope. MG-230 (passed) then built six of them
with an interval/time relationship oracle each: the delayed canon at the same pitch (delayed unison), the interval canon,
the diminution and augmentation canons, the stretto and the fugal exposition. Three more forms named by the review were
already in the strategy catalogue before MG-230: the canon at the octave, the mirror canon (canon by inversion) and the
crab canon. MG-230 used those three only as negatives for its own oracles; nothing proves that they are what their names
say. This feature closes the residual: every one of the nine forms is in the catalogue and each is proved by a named
test with an oracle of its own.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every named form can be found in the catalogue (Priority: P1)

A composer looking for a canon at the octave, by inversion, crab, delayed unison, at an interval, by diminution or
augmentation, a stretto or a fugal exposition finds each as one strategy of the catalogue.

**Why this priority**: it is the review's ask itself; a form that is not in the catalogue cannot be used.

**Independent Test**: a coverage test lists the nine forms with their catalogue ids and the test that proves each, and
checks that every id is registered and runs.

**Acceptance Scenarios**:

1. **Given** the built-in catalogue, **When** the coverage test looks up the nine ids (canon_at_octave, mirror_canon,
   crab_canon, cnf_delayed_canon, cnf_interval_canon, cnf_diminution_canon, cnf_augmentation_canon, cnf_stretto,
   cnf_fugal_exposition), **Then** each is registered, belongs to the canon family and produces notes on the catalogue
   fixture context.
2. **Given** the coverage table, **When** it is read, **Then** each of the nine forms names the test that proves its
   relationship (test_canonic_forms for the six MG-230 forms, test_canon_coverage for the three older ones).

### User Story 2 - The older three canons are what their names say (Priority: P1)

A composer who picks the canon at the octave, the mirror canon or the crab canon gets a follower that is exactly the
named transformation of the leader.

**Why this priority**: without an oracle of their own the three forms are covered only by name.

**Independent Test**: each of the three strategies is run on five seeds in four contexts; its notes are split into leader
and follower by the form's own transformation, and every note must belong to exactly one leader/follower pair (or be a
leader note whose image falls after the end of the span).

**Acceptance Scenarios**:

1. **Given** canon_at_octave, **When** it runs, **Then** every follower note is a leader note one bar later and 12
   semitones lower, with the same duration (cut at the end of the span when it would pass it); leader notes whose image
   would start at or after the end of the span have no follower.
2. **Given** mirror_canon, **When** it runs, **Then** every follower note is a leader note two beats later whose pitch is
   the leader pitch mirrored about the first leader pitch and then moved to the nearest pitch of the key.
3. **Given** crab_canon, **When** it runs, **Then** the notes pair up so that each pair is a note and its exact retrograde
   over the span (start s and end e become start t0 + t1 - e, same pitch, same duration).

### User Story 3 - Each oracle rejects a wrong form (Priority: P2)

**Independent Test**: each of the three oracles is applied to the other two forms and to planted mutations.

**Acceptance Scenarios**:

1. **Given** the output of one of the three forms, **When** another form's oracle is applied, **Then** it fails on at
   least one seed and context.
2. **Given** a correct output with one follower note moved by one semitone, or one follower note removed, **When** the
   form's own oracle is applied, **Then** it fails.

### Edge Cases

- A leader note whose transformed image would start at or after the span end has no follower (octave and mirror canons
  drop such images); the oracle accepts it as an unpaired leader note.
- A follower that would pass the span end may be cut to the span end by the catalogue run; the oracle accepts a follower
  whose duration equals the leader's duration cut to the span end.
- Metres 3/4 and 6/8: "one bar" and "two beats" are read from the active metre of the context.
- A context without harmony (the key alone) is one of the four contexts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A coverage test MUST list the nine forms of AC-1 with their catalogue ids and the proving test, and MUST check
  that each id is registered in the built-in catalogue, is in the canon family and gives notes on the catalogue fixture
  context.
- **FR-002**: An octave-canon oracle MUST accept a note set only when the notes split into leader notes and followers where
  each follower is (start + 1 bar, pitch - 12, same duration cut to the span end) of exactly one leader note, and every
  leader note without a follower has its image start at or after the span end.
- **FR-003**: An inversion-canon oracle MUST do the same with the image (start + 2 beats, pitch = the key pitch nearest to
  2 x axis - pitch, same duration cut to the span end), where the axis is the pitch of the earliest note; when that pitch is not in the key and the key pitches one step below and above are equally near, either is accepted.
- **FR-004**: A crab-canon oracle MUST accept a note set only when all notes pair up into (note, retrograde image) pairs,
  the image being (t0 + t1 - end, same pitch, same duration).
- **FR-005**: Each oracle MUST hold for its own form on 5 seeds x 4 contexts (D minor 4/4, E major 3/4, D minor 6/8,
  G major without harmony) and MUST fail for each of the other two forms on at least one seed and context, and for each
  planted mutation (one follower moved by a semitone; one follower removed). A run that gives no notes counts as a failure, never as a skip.
- **FR-006**: The six MG-230 forms stay proved by test_canonic_forms unchanged; this feature does not edit that test.
- **FR-007**: No product code, default song, catalogue fixture or baseline fingerprint changes (the 118 baseline
  fingerprints are checked again by the new test).

### Key Entities

- **Coverage row**: form name of AC-1, catalogue id, proving test.
- **Oracle**: a function of the context and the rendered notes that says whether they are the named canon.

## Success Criteria *(mandatory)*

- **SC-001**: 9 of 9 forms named in AC-1 map to a registered catalogue id that gives notes (100%).
- **SC-002**: The three new oracles hold on 60 of 60 runs of their own forms (3 forms x 5 seeds x 4 contexts).
- **SC-003**: Each new oracle fails for each of the other two forms on at least one run, and for 100% of the planted
  mutations.
- **SC-004**: 118 of 118 baseline fingerprints unchanged; no file outside tests/ and the spec folder changes.

## Assumptions

- "Delayed unison" is the delayed canon at the same pitch (cnf_delayed_canon, MG-230 FR-003); "at an interval" is
  cnf_interval_canon; MG-230's oracles are its proof.
- The three older forms are original implementations (catalogue provenance texts); no work is copied or imitated.
- Non-goals: changing any canon strategy, new canon forms (mensuration canons, tonal answers, more than three voices).
- Dependency: MG-229 and MG-230 are passed; this feature only reads their code.
