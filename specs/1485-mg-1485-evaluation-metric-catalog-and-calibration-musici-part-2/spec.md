# Feature Specification: Octave-band metrics counted from the lowest sounding note (MG-1485)

**Feature Branch**: `feat/w1-metrics-research`
**Created**: 2026-12-19
**Status**: Draft
**Input**: MG-1485 AC-3 (source CAP-0155, owner-started 2026-12-19 "run the features from research"), with research's
binding ruling `MidiGenesis-tmp/research-r/mg1485-ruling.md` (2026-12-19). Keep `pitch.register_shift_jsd` and
`texture.register_occupancy` unchanged, with their fixture hashes. Add new ids with bands relative to the lowest sounding
pitch, declared invariant under transpose. The old cards stay "doubt" until a cited relations result settles them. No
relation is marked invariant without a cited result.

## Clarifications

### Session 2026-12-19

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Is the reference pitch L the lowest pitched note of the whole song or of each section? → A: Of the whole song (one
  reference for both ids), so a transposition by k moves L by exactly k and every relative band is unchanged.
- Q: How does the metamorphic test transpose a note that would leave 0..127? → A: It clamps the pitch to the range edge
  (the clipping case); such a case is reported "not invariant" and is excluded from the byte-equality requirement.
- Q: Which registry family and order do the new ids take? → A: A new family `relative_register`, appended after the
  literature family in the order pitch.relative_register_shift_jsd, texture.relative_register_occupancy; source "original
  implementation; bands from the lowest sounding pitch (research ruling MG-1485)".
- Q: What happens to the e43 capture and platform pins on this branch? → A: They are not rewritten; if a test requires a
  new capture version it is recorded beside the old one under ruling 253, otherwise the lead records one version for the
  whole metric group after merge (as MG-3586 did for MG-1253).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Register change that does not depend on the key (Priority: P1)

A musician (or an AI role reading the catalogue) compares how much a song's register moves between sections. Today's
octave-band metrics cut the pitch range at fixed MIDI octaves (C-1, C0, C1 ...), so the same song played a semitone
higher can land its notes in different bands and get a different value. The musician asks for the register descriptors
that count octave bands from the song's own lowest sounding pitched note, so the value describes the music and not the
key it is played in.

**Why this priority**: it is the capability itself: two new catalogue descriptors with a stated formula and units.

**Independent Test**: `core.relative_register_known` computes both new ids on planted songs with hand-computed answers
(one band, two bands, a section that jumps an octave, overlapping notes) and on planted failures (no pitched note, one
section) that must read unknown with their reason.

**Acceptance Scenarios**:

1. **Given** a song whose pitched notes span exactly one octave above its lowest note, **When** the catalogue is
   computed, **Then** `texture.relative_register_occupancy` reads 1 band at every sounding moment (raw 1) whatever the
   song's key.
2. **Given** two sections where the second plays every note an octave higher than the first, **When** the catalogue
   is computed, **Then** `pitch.relative_register_shift_jsd` reads 1 (the two band histograms do not overlap).
3. **Given** a song with only drum notes, **When** the catalogue is computed, **Then** both new ids read unknown with the
   reason "no pitched note" (or "fewer than two sections containing pitched notes"), never 0.

---

### User Story 2 - The invariance is proven, not assumed (Priority: P1)

Research marks a relation invariant only with a cited result. The feature's own planted metamorphic test is that result:
it transposes planted songs by +1, +7, +12, -12 and -5 semitones and checks the new values are byte-equal, and it shows
the one case where the claim does not hold (notes pushed past the MIDI range edge are clipped).

**Why this priority**: AC-3 forbids an invariant declaration without a cited result.

**Independent Test**: `core.relative_register_metamorphic` runs the five transposes over at least three planted songs
and the four MG-3716 gate-matching charts (`tests/fixtures/target/gate-matching`), requires byte-equal values of both new
ids, and requires a planted clipping case (a note at MIDI 125 transposed +7) to be reported "not invariant".

**Acceptance Scenarios**:

1. **Given** any of the planted songs and charts, **When** it is transposed by +1, +7, +12, -12 or -5 with every
   pitched note staying inside 0..127, **Then** both new ids are byte-equal (raw, normalized, confidence, unknown flag)
   to the untransposed values.
2. **Given** the planted clipping song, **When** it is transposed so a note would pass 127 and is clipped, **Then** the
   test reports that case as not invariant (the values differ) and still passes, because the declaration is scoped to
   "within range, pitched lanes".
3. **Given** the relation table, **When** the transpose cell of a new id is read, **Then** it is invariant with a reason
   that names the scope "within range, pitched lanes" and cites `core.relative_register_metamorphic`.

---

### User Story 3 - Nothing already measured moves (Priority: P1)

Charts, lock statistics and evidence captures read the existing ids. Adding the new ids must not move any existing
value.

**Why this priority**: research's CHART rule: while remedy round 2 is open nothing may change a value the locked CHART or
the remedy rerun reads.

**Independent Test**: `core.metrics_identity_w1` compares every metric value registered before this branch on the
planted fixtures against a recording taken at the base revision (byte-equal); `cli.chart_bytes_mg3527` stays green.

**Acceptance Scenarios**:

1. **Given** the recording of all metric values at the base revision, **When** the catalogue is computed after this
   feature, **Then** every old id has byte-identical values and the only differences are new rows.
2. **Given** `pitch.register_shift_jsd` and `texture.register_occupancy`, **When** their registry entries and relation
   rows are read, **Then** formula, values and the undeclared ("doubt") transpose cell are unchanged.

### Edge Cases

- Lowest sounding pitch L is taken over pitched notes with duration > 0 and pitch 0..127; drum and percussion lanes
  (drum or percussion role, or channel 10) never set L and never count.
- A song with one pitched note: occupancy is 1 band; the shift metric is unknown (fewer than two sections).
- Clipping: the transposition itself clips notes at 0 or 127, which changes the intervals; the invariance does not
  hold there and is never claimed.
- Sections with no pitched notes are skipped exactly as `pitch.register_shift_jsd` skips them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The catalogue MUST register `pitch.relative_register_shift_jsd`: per section, the duration-weighted
  histogram of relative octave bands, band = (pitch - L) div 12 where L is the song's lowest pitched note, over pitched
  notes starting in the section; raw = mean Jensen-Shannon divergence (log2, 0..1) between consecutive sections that
  contain pitched notes; normalized = raw; units "JS divergence (bits, 0..1)"; unknown when fewer than two sections
  contain pitched notes.
- **FR-002**: The catalogue MUST register `texture.relative_register_occupancy`: over the sounding segments of pitched
  notes (the construction of `texture.register_occupancy`), o = distinct relative octave bands (pitch - L) div 12
  sounding; raw = sum(o x length) / active time; normalized = (raw - 1) / 4 clamped to 0..1; units "octave bands";
  unknown when there is no pitched note.
- **FR-003**: Both new ids MUST be descriptors in the metric catalogue only: they join no CHART family, no lock rule and
  no composite weight profile, and the CHART code paths and chart2/lock files are not edited.
- **FR-004**: The relation table MUST declare the transpose cell of both new ids invariant, with a reason that states
  the scope "within range, pitched lanes" and cites the test `core.relative_register_metamorphic`; their other cells
  follow the old ids' rows.
- **FR-005**: The metric cards of both new ids MUST state that drum and percussion lanes are excluded and that the
  invariance holds only within the MIDI range.
- **FR-006**: `core.relative_register_metamorphic` MUST apply transposes +1, +7, +12, -12 and -5 to at least three
  planted songs and to the four MG-3716 gate-matching charts, require byte-equal values for both new ids when no note
  leaves 0..127, and report a planted clipping case as not invariant.
- **FR-007**: `pitch.register_shift_jsd` and `texture.register_occupancy` MUST keep their registry entries, values,
  relation rows ("doubt" transpose cell) and fixture hashes unchanged; the seam-frozen sources that hold them are not
  edited.
- **FR-008**: Every metric value registered before this feature MUST stay byte-identical on the planted fixtures
  (`core.metrics_identity_w1`), and `cli.chart_bytes_mg3527` MUST stay green.
- **FR-009**: Evidence captures that list the registry (the e43 `validity_levels.json` capture, platform pins) MUST NOT
  be rewritten in place; where a capture records the registry size or relation hash, a new version is recorded beside
  the old one under research ruling 253, and the old one stays valid at its revision.

### Key Entities

- **Relative octave band**: (pitch - L) div 12 for a pitched note, L the song's lowest pitched note.
- **Metamorphic case**: one fixture, one transpose k, the two new ids' values before and after, and the verdict
  invariant / not invariant.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both new ids are listed by the catalogue with formula, units, direction, unknown rule, source and card, and
  read the hand-computed answers on every planted song (5 or more known-answer cases).
- **SC-002**: 5 transposes x (3 or more planted songs + 4 gate-matching charts) = 35 or more cases give byte-equal values,
  and the planted clipping case is reported not invariant.
- **SC-003**: 0 old metric values differ from the base recording on the planted fixtures; `cli.chart_bytes_mg3527`
  passes.

## Assumptions

- "The song's lowest sounding pitch" is the lowest pitch among pitched notes with duration > 0 over the whole song (not
  per section), so both new ids share one reference and transposition moves it by exactly k.
- The MG-3716 gate-matching charts are read through the chart importer already used by the v4 gate tests.
- The e43 capture is not regenerated by this branch if no test requires it; its new version is then recorded once for
  the whole metric group at integration (ruling 253), as MG-3586 did for MG-1253.
