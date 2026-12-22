# Feature Specification: Album motif map exact sites, expected count and repeat artifact (MG-2674, extends MG-703)

**Feature Branch**: `feat/r7-g144-album` (slot 1)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2674, rule-8 addition to the passed MG-703 (album motif map with chance baseline).
Residual: AC-1 exact/transposed/no-op recurrence classification; AC-2 the verdict is checked but the exact reported
expected count is unverified; AC-3 the chance-band oracle exists but exact per-site and full-artifact repeat coverage are
not verified."

The words used here: the **motif map** is MG-703's report of where each album bible motif occurs (song, track, voice,
bar, form, type, transposition) beside a chance baseline; a **whole use** is an occurrence that is not a fragment; the
**expected count** is the number of songs expected to show a use by chance (the sum of the per-song chance rates); the
**band upper count** is the upper end of the 95% chance band over those rates; the **artifact** is the map's whole JSON
output.

## Clarifications

### Session 2026-12-22

- Q: Which voice must each planted site report? → A: The planted track holds one melodic line only, so all three
  sites must name the same voice, the top voice line of that track (the one the detector names first); the test
  asserts the voice is identical for the three sites and is the track's first voice.
- Q: How many chance draws does the test use? → A: MG-703's default 1,000 draws and default seed, so the asserted
  expected count is the one the product reports by default.
- Q: How are the planted sites kept apart so that one site cannot run into the next? → A: Each use starts at its bar
  and is followed by at least one empty bar before the next site (bars 2, 6, 10 with a five-note motif lasting 1.25 bars).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every planted site found exactly, and nothing else (Priority: P1)

A reviewer plants the MG-703 five-note test motif in a synthetic song at known bars: once unchanged, once up 5
semitones, once down 3 semitones. The motif map's whole uses on the planted track are exactly these three sites, each
with the planted bar, the prime form, the right transposition and a type that classifies it as an exact or a transposed
recurrence.

**Why this priority**: AC-3's per-site coverage and AC-1's exact/transposed classification.

**Independent Test**: core test `core.album_motif_map_exact_sites`.

**Acceptance Scenarios**:

1. **Given** the motif planted unchanged at bar 2, **When** the map is built, **Then** a whole use at bar 2, prime form,
   0 semitones, type exact or reharmonised: classified **exact**.
2. **Given** the motif planted +5 at bar 6 and -3 at bar 10, **When** the map is built, **Then** whole uses at bars 6
   and 10, prime form, semitones +5 and -3, type transposed: classified **transposed**.
3. **Given** the planted track, **When** the whole uses on it are listed, **Then** there are exactly 3 (no extra site).

---

### User Story 2 - The no-op song (Priority: P1)

A second synthetic song holds one pitch repeated (no melodic interval). It never states the motif: the map lists no
occurrence for it, its chance rate is null (no interval pool) and it is not counted among the songs searched.

**Why this priority**: AC-1's no-op recurrence.

**Independent Test**: part of `core.album_motif_map_exact_sites`.

**Acceptance Scenarios**:

1. **Given** the one-pitch song, **When** the map is built, **Then** its cell has 0 occurrences, 0 whole uses, chance
   rate null, and songs searched is 1 (the planted song only).

---

### User Story 3 - Expected count, band and the whole artifact on repeat (Priority: P2)

The reviewer recomputes the expected count as the sum of the per-song chance rates and the band upper count from the
same rates, and compares them with the reported values; then rebuilds the map from fresh copies of the same inputs and
compares the whole JSON artifact byte for byte.

**Why this priority**: AC-2 (exact expected count) and AC-3 (full-artifact repeat).

**Independent Test**: part of `core.album_motif_map_exact_sites`.

**Acceptance Scenarios**:

1. **Given** the map, **When** the reported expected count is compared with the sum of the songs' chance rates,
   **Then** they agree to 1e-12, and the band upper count equals the recomputed Poisson-binomial upper end at 0.95.
2. **Given** fresh copies of both songs and the motif, **When** the map is rebuilt, **Then** the whole JSON artifact is
   byte-identical.

### Edge Cases

- A planted transposition whose notes also match a fragment elsewhere: fragments are not whole uses and are not counted
  in the "exactly 3" rule.
- The planted song's chance rate may be 0 or positive; the expected-count rule holds either way.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The new test MUST use synthetic songs only (no copied music) and the MG-703 test motif.
- **FR-002**: It MUST assert each planted whole use's track, voice, bar, form, type and semitones, and that the planted
  track has no other whole use.
- **FR-003**: It MUST classify each whole use by the rule: prime form, 0 semitones and type exact or reharmonised =
  exact; type transposed with nonzero semitones = transposed; and a song with no occurrence = no recurrence.
- **FR-004**: It MUST assert the no-op song has 0 occurrences, chance rate null and is not counted in songs searched.
- **FR-005**: It MUST assert the reported expected count equals the sum of the per-song chance rates (1e-12) and the
  band upper count equals the recomputed upper end.
- **FR-006**: It MUST assert the whole JSON artifact is byte-identical when rebuilt from fresh copies of the inputs.
- **FR-007**: No product code, MG-703 golden file or MG-703 test changes.

### Key Entities

- **Planted site**: bar, form, transposition, expected class (exact or transposed).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 planted sites found with the planted bar and transposition, and 0 extra whole uses on the planted
  track.
- **SC-002**: The no-op song shows 0 occurrences.
- **SC-003**: Reported and recomputed expected counts differ by at most 1e-12.
- **SC-004**: Two builds give byte-identical artifacts.

## Assumptions

- Proposed split (not built here, other album features own them): transition audition behind an album coherence
  outlier, locked-order shuffles, song-to-song relations, permutation sequencing, the near-duplicate guard and the album
  loop named in AC-1.
- The test uses the default chance options of MG-703 (1,000 draws, default seed).
