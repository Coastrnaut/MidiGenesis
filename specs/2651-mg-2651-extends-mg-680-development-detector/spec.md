# Feature Specification: MG-2651 development checks report

**Feature**: `2651-mg-2651-extends-mg-680-development-detector` · **Created**: 2026-12-22 · **Status**: Draft
**Input**: ledger MG-2651 (rule-8 addition to the passed MG-680, source R8-378), AC-1..AC-5. Tests backlog.r8_378.ac01..ac05.

A checks report (`mg.development.checks/1`) around the MG-680 development detector. The detector, its eight types and its
report are not changed; the checks only call it.

## Clarifications

### Session 2026-12-22

- Q: Which finding does the label check read when several overlap the labelled place? → A: The finding in the labelled
  track whose start is nearest the labelled bar and beat (earliest on a tie); a finding counts at the place when its span
  holds the labelled onset.
- Q: Which motif notes are mirrored for the inversion? → A: Pitch p becomes 2*first - p, timing unchanged; notes outside
  0..127 make the inversion search report `development.checks.inversion_range` and no hits.
- Q: How are random chance patterns kept valid? → A: Pitches are clamped to 0..127 after each step; the same rhythm and
  first pitch as the motif.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A planted change is read, not trusted (Priority: P1)

As a researcher, I want a check that takes a song already made with a planted change plus its expected label and reads the
detector's finding at that place, naming each field that differs (type, locator, note change), so making a change and
finding it are judged apart (backlog.r8_378.ac01).

**Independent Test**: a motif copied up 5 semitones at bar 5 with label {transposed, LEAD, bar 5 beat 1, +5, its note ids}
gives no mismatch; the same song with the label type `augmented` names `type`; label bar 6 names `locator`; a label whose
note ids are not the notes at the place names `note_change`; a label with no finding at the place names `missing`.

**Acceptance Scenarios**:

1. **Given** a correct label, **When** checked, **Then** the mismatch list is empty and the finding is quoted.
2. **Given** a wrong type, bar or semitones, **When** checked, **Then** the matching field name is listed.
3. **Given** a label at a place with no finding, **When** checked, **Then** `missing` is listed.

### User Story 2 - Matches traced across albums (Priority: P1)

As a researcher, I want a motif traced across the songs of one or more albums, with false hits (hits in songs not labelled
to hold it) counted within the motif's own album and across album boundaries separately (backlog.r8_378.ac02).

**Independent Test**: album A (song 1 holds the motif, song 2 not) and album B (song 3 holds the motif copied, song 4 not):
the trace lists hits per song; a planted unlabelled copy in song 4 counts as one false hit across albums, none within.

**Acceptance Scenarios**:

1. **Given** songs with labels and albums, **When** traced, **Then** each song lists its whole-motif hits (not fragmented).
2. **Given** an unlabelled song with a hit, **When** traced, **Then** it counts as a false hit, within or across by its album.
3. **Given** no unlabelled songs in a group, **When** traced, **Then** that group's rate is null, not 0.

### User Story 3 - Error beside chance (Priority: P2)

As a researcher, I want misses and false hits from independent labels reported beside a chance baseline, so a detection
rate is never read without what random patterns of the same rhythm would score (backlog.r8_378.ac03).

**Independent Test**: on the four songs, miss rate and false-hit rate are reported with the chance hit rate of 50 seeded
random patterns; the same seed gives the same report; another seed may differ only in the chance part.

**Acceptance Scenarios**:

1. **Given** labelled songs, **When** reported, **Then** misses, false hits and their rates appear with the chance rate,
   pattern count and seed.
2. **Given** the same inputs and seed, **When** reported twice, **Then** the reports are byte-identical.

### User Story 4 - The claim is static and bounded (Priority: P2)

As a reader, I want the report to say its claim is static, limited to the named fixture and evidence tests, so it is never
read as a general recognition rate (backlog.r8_378.ac04).

**Independent Test**: the report's `claim` block says `static`, names the fixture and lists the evidence test names; a
report with an empty fixture name is refused.

**Acceptance Scenarios**:

1. **Given** a report, **When** read, **Then** `claim.kind` is `static` with `claim.fixture` and `claim.evidence`.
2. **Given** an empty fixture name, **When** built, **Then** it is refused with `development.checks.scope`.

### User Story 5 - Inversion class (Priority: P2)

As a researcher, I want an inversion class: the motif mirrored around its first pitch searched with the same detector, its
hits reported under class `inverted` with the detector's developed type (backlog.r8_378.ac05).

**Independent Test**: a song holding the motif's inversion at bar 9 gives an `inverted` hit at bar 9; the prime search of
MG-680 on that song is unchanged and does not report it as a whole-motif hit.

**Acceptance Scenarios**:

1. **Given** an inverted copy, **When** searched, **Then** one `inverted` hit at its bar with the developed type.
2. **Given** the same song, **When** MG-680 runs alone, **Then** its report is byte-identical to before this feature.

### Edge Cases

- A motif the detector refuses (fewer than 3 notes) gives the detector's error, unchanged.
- The source passage itself is never a hit.
- Songs with no pitched track count no hit and are listed with the detector's error.
- An inversion that leaves 0..127 is refused (`development.checks.inversion_range`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The label check reads only the detector's findings on the given song; it names `type`, `locator` (track, bar,
  beat), `semitones`, `note_change` (the label's note ids are not exactly the song's notes at the finding's span in the
  named track) and `missing`.
- **FR-002**: The album trace counts whole-motif hits (type not `fragmented`, not the source) per song; false hits are hits
  in songs labelled without the motif, split by same album as the motif or other album; rates are false-hit songs over
  unlabelled songs per group, null when the group is empty.
- **FR-003**: Detection error: misses (labelled songs with no hit) and false hits, with rates, beside a chance rate: the
  share of (pattern, song) pairs with a whole hit over N seeded random patterns keeping the motif's rhythm and first pitch,
  intervals drawn uniformly from -5..+5 (one draw per statement), default N 50, seed recorded.
- **FR-004**: Every report carries `claim` {kind `static`, fixture, evidence}; an empty fixture is refused
  (`development.checks.scope`).
- **FR-005**: The inversion class mirrors pitches around the motif's first pitch, runs the same detector and reports its
  hits as class `inverted` with the developed type; MG-680's types and report do not change.
- **FR-006**: Offline, deterministic, Qt-free; no metric registry row, no CHART read.

### Key Entities

- **Planted label**: type, track, bar, beat, semitones, note ids.
- **Label check**: mismatches, the finding read.
- **Album song**: album, id, song, holds motif (label).
- **Trace**: per-song hits, false hits within/across, rates.
- **Chance baseline**: patterns, seed, rate.
- **Claim**: kind, fixture, evidence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: backlog.r8_378.ac01..ac05 pass; core.r6_development_detector still passes.
- **SC-002**: Planted faults: each wrong label field is named (AC-1); an unlabelled copy is counted (AC-2); disabling each
  check fails its test.
- **SC-003**: 0 USD, no network.

## Assumptions

- Album trace uses the top-voice detector of MG-680; the all-voice search (MG-687) and album map (MG-703) are unchanged.
- The report is a library result; a CLI surface is not part of this id.
