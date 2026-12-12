# Feature Specification: Groove descriptors with a shuffled-pairing baseline

**Feature Branch**: `feat/b1000-metrics-2` (group MG-1253, MG-1264, MG-1270, MG-1233, MG-1234)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1233 (backlog group PG-09, source keys P3-01 and CX015-0522; nearest MG-264). Scope: every MG-264
cross-track groove descriptor is reported with a seeded shuffled-pairing baseline and a style reference value where one
exists. AC-1: analyze --json gives value, shuffled_baseline and reference fields for groove.kick_bass_alignment [pass:
dev fixture with kick and bass / fail: value only]. AC-2: the shuffled baseline is reproducible for a fixed seed and
differs from the value on a locked-groove fixture [pass: four-on-the-floor fixture / fail: baseline equal to the value by
construction].

## Clarifications

### Session 2026-12-12

The run is autonomous: each question was answered with the recommended, reversible default.

- Q: What is shuffled? → A: Both the pairing of bars between parts and the position of each part's bar content inside the
  bar. Pairing bars alone returns the value on loop-based music, which AC-2 names as the failure.
- Q: What is the reference value? → A: The documented style range the registry already holds for the declared style; null
  with a reason when there is none.
- Q: How many shuffles and which seed? → A: 200 and 20261212, both printed in the report.
- Q: Is the baseline on the raw or on the normalized scale? → A: Normalized, the scale of `value`, so they can be
  compared directly.

## User Scenarios & Testing *(mandatory)*

The user is a person or agent reading how well the parts of a song lock together.

### User Story 1 - Know whether the parts lock more than by chance (Priority: P1)

A kick and bass alignment of 0.6 means little alone: busy parts coincide often by accident. Next to the value the report
shows what the same parts give when they are paired at random.

**Why this priority**: it is the feature (AC-1, AC-2).

**Independent Test**: analyse a four-on-the-floor song with the bass on every kick.

**Acceptance Scenarios**:

1. **Given** a song with kick and bass, **When** it is analysed, **Then** the entry for `groove.kick_bass_alignment` has
   `value`, `shuffled_baseline` and `reference` (AC-1 pass; an entry with the value only fails the check).
2. **Given** the four-on-the-floor song, **When** it is analysed twice with the same seed, **Then** the value is 1 and the
   baseline is the same both times and lies clearly below the value (AC-2 pass).
3. **Given** the same song, **When** bars are only re-paired without moving notes inside the bar, **Then** the result
   would equal the value, because all bars are alike; the baseline must not be built that way (AC-2 planted failure).
4. **Given** another seed, **When** the song is analysed, **Then** the draws differ and the report names that seed.

---

### User Story 2 - See the style's usual range (Priority: P2)

**Why this priority**: the second half of the scope.

**Independent Test**: analyse the song with and without a declared analysis style.

**Acceptance Scenarios**:

1. **Given** a song whose analysis style is house, **When** it is analysed, **Then** `reference` holds the style, the
   documented range, its basis and whether the value is below, within or above it.
2. **Given** a song without a style, or a style without a range for the descriptor, **When** it is analysed, **Then**
   `reference` is null and `reference_note` gives the reason.

### Edge Cases

- A descriptor whose value is unknown (for example no bass) has null value and null baseline, with the reason.
- A song with fewer than two parts has nothing to pair: every baseline is null with the reason.
- A descriptor can be unknown in some draws. The report gives the number of draws that counted; with none the baseline is
  null.
- Bars of different length (meter changes) are only swapped with bars of the same meter.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio analyze --all --json` MUST report a block `groove_baseline` with schema `mg.groove_baseline/1` and
  one entry for each descriptor of the groove family, in registry order.
- **FR-002**: Each entry MUST hold `id`, `value` and `raw` (equal to the registry report of the same song),
  `shuffled_baseline`, `reference` and, when one of them is null, the reason.
- **FR-003**: One shuffle MUST keep the first part as it is and, for every other part, (a) give each bar the content of a
  randomly drawn bar of the same meter of the same part, each bar used once, and (b) rotate that content inside the bar by
  a random whole number of sixteenths, drawn evenly from all sixteenths of the bar. Parts are tracks with notes, so the
  instruments of one drum track move together. Each part keeps its notes, velocities and number of onsets.
- **FR-004**: The baseline MUST be computed by the same descriptor rules on the shuffled song and hold the mean, the 2.5%
  and 97.5% points (nearest rank) and `share_at_or_above` (share of draws at or above the value), all on the normalized
  scale, with `draws_counted`.
- **FR-005**: The report MUST state the null ("shuffled pairing": both steps of FR-003), the seed and the number of
  shuffles. Default: 200 shuffles, seed 20261212. The same song, seed and number give the same report byte for byte. The command always uses the defaults; another
  seed or number is a setting of the measurement for tests and later callers.
- **FR-006**: `reference` MUST be the existing documented style range of the song's declared analysis style, marked
  uncalibrated as its basis text says; none is invented.
- **FR-007**: The report MUST say that it describes coordination between parts and not groove quality.
- **FR-008**: The groove descriptors, their registry entries and values MUST NOT change, and no score, gate or default
  `analyze` output changes.
- **FR-009**: The computation MUST be read-only, offline and Qt-free, and use the project's own seeded random numbers.

### Key Entities

- **Groove baseline entry**: one descriptor with value, chance baseline and style reference.
- **Shuffle**: one random pairing of the song's parts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the four-on-the-floor fixture the value is 1, the baseline mean is below 0.6 and no more than 5% of the
  draws reach the value.
- **SC-002**: Two runs with the same seed are identical; another seed gives another mean.
- **SC-003**: Every groove descriptor has an entry with all fields present, null ones with a reason.

## Assumptions

- Moving content inside the bar is needed because loop-based music has equal bars; swapping bars alone would give the
  value back.
- `--all` is the right place: groove descriptors are only printed there, and the default output is fixed by earlier
  contracts. The older `midigenesis analyze` output is compared with fixed files and stays as it is.
