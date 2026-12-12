# Feature Specification: Album cross-track motif link rate with a chance baseline

**Feature Branch**: `feat/b1000-metrics-2` (group MG-1253, MG-1264, MG-1270, MG-1233, MG-1234)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1234 (backlog group PG-10, source keys P3-02, CX015-0531, codex-wave-010:236 and the unbundled CX015-0136;
nearest MG-788 and MG-703). Scope: a studio command reports the held-out cross-track motif link rate of an album over
all-voice fingerprints with its chance baseline, for albums with or without a bible. AC-1: on a planted 3-song album
sharing one motif in an inner voice, the command reports a link rate above its chance baseline [pass: planted album /
fail: command reading the top line only]. AC-2: on a planted album with no shared material the rate is within the chance
interval [pass: planted unrelated songs / fail: rate computed against the bible only]. Earlier request with the same
command name and output needs: `docs/lab/engineering/rounds/round6/amendment-queue.md` item (e), `studio album links`.

## Clarifications

### Session 2026-12-12

The run is autonomous: each question was answered with the recommended, reversible default.

- Q: What does "held out" mean for an album without a bible? → A: Nothing is declared, so nothing is removed and every
  figure counts.
- Q: What is the rate a share of? → A: Of the different figures of each song, pooled over songs. A share of songs or song
  pairs would be 0 or 1 for small albums and say little.
- Q: How is chance modelled? → A: By putting the steps of each voice line in random order. Each song keeps its own step
  vocabulary, so common steps stay common.
- Q: What is the command called? → A: `studio album links`, the name already requested for the E31 analysis.

## User Scenarios & Testing *(mandatory)*

The user is a person or agent who wants to know whether the songs of an album share musical material that nobody declared.

### User Story 1 - See whether an album's songs are musically linked (Priority: P1)

The motif map answers "where are the declared motifs?". This command answers "how much undeclared material do the songs
share, and is that more than chance?".

**Why this priority**: it is the feature (AC-1, AC-2).

**Independent Test**: a planted album of three unrelated songs with one six-note or longer motif hidden in an inner voice
of each, and the same album without the motif.

**Acceptance Scenarios**:

1. **Given** the planted album, **When** the links are measured, **Then** the link rate lies above the upper end of the
   chance interval, the verdict is `above_chance` and the listed links name the songs, tracks, voices and bars (AC-1
   pass).
2. **Given** the same album, **When** only the top line of each track is read, **Then** the motif is not found: that rate
   is lower than the all-voice rate (AC-1 planted failure).
3. **Given** the album without the shared motif, **When** it is measured, **Then** the rate lies within the chance
   interval and the verdict is `within_chance` (AC-2 pass).
4. **Given** the planted album without a bible, **When** it is measured, **Then** it has the same rate as with an empty
   bible: the command does not need declared motifs (AC-2 planted failure).
5. **Given** the planted album whose bible declares the planted motif, **When** it is measured, **Then** that motif's own
   figures are held out and no longer count as links.

### Edge Cases

- Fewer than two songs with a song version and enough notes: the outcome is `not_measured` with a reason; the rate and
  baseline are null, never 0.
- Songs without a stored version are listed as not measured and left out.
- A bible motif of fewer than four pitched notes is too short to hold out; it is listed as such.
- Percussion is never read. Transposed or uniformly faster or slower statements count as the same material.
- A short common figure (a repeated note, a scale run) can link songs by chance; that is what the baseline is for.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio album links` MUST report the link rate of the workspace album, or of the album revision named with
  `--album`, read-only, with the same album addressing and refusals as `studio album motif-map`.
- **FR-002**: A figure MUST be the existing all-voice melodic fingerprint unit: six consecutive notes of one voice line
  described by four steps of interval and relative timing. Every voice line of every pitched track is read.
- **FR-003**: Held out MUST mean: a figure is not counted when it lies inside a declared bible motif or contains one
  whole, comparing steps. A motif of fewer than four notes holds nothing out and is listed with the reason.
- **FR-004**: The link rate MUST be the share of a song's different held-out figures that also occur in at least one other
  song, pooled over songs: figures linked / figures, where a figure counts once in each song that has it.
- **FR-005**: The chance baseline MUST be computed by the same rule on shuffled songs: the steps of every voice line are
  put in random order, which keeps each song's own steps, number of notes and voices. It MUST give the mean and the 2.5%
  and 97.5% points (nearest rank), the seed, the number of draws and the null in words. Default: 200 draws, seed 20261212. The
  command always uses the defaults; another seed or number is a setting of the measurement.
- **FR-006**: The verdict MUST be `above_chance`, `within_chance` or `below_chance` by comparing the rate with that
  interval (its ends are within), and `rate_over_chance` MUST be the rate minus the chance mean.
- **FR-007**: The report MUST list, per song, its figures and linked figures, and the links themselves: the figure's steps
  and, for each song that has it, track, voice and bar of the first occurrence. At most 100 links are listed, ordered by
  the number of songs and then by the figure; the total is always given.
- **FR-008**: Outcomes MUST be `measured` and `not_measured`, both a successful command.
- **FR-009**: The output MUST be byte-identical on repeat and say that it measures similarity against chance, not quality
  and not a legal finding of copying.
- **FR-010**: The measurement MUST be offline and Qt-free and change no existing fingerprint, motif map or album command.

### Key Entities

- **Figure**: one fingerprint unit of a song.
- **Link**: a held-out figure that two or more songs share.
- **Chance baseline**: the link rates of albums with shuffled steps.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted album is above chance in all-voice reading, and its top-line rate is lower than the all-voice
  rate.
- **SC-002**: The unrelated album is within chance.
- **SC-003**: Declaring the planted motif in the bible lowers the number of linked figures.
- **SC-004**: Two runs give identical output.

## Assumptions

- The fingerprint reading follows this feature's scope ("over all-voice fingerprints"). MG-1879 and MG-2240 describe a
  link found by the motif-map detector; that is a later, different rule and is not built here.
- The E31 analysis reads `rate_over_chance` from this command's result, so that name is used.
- `studio auto album` writing an album record is a separate request and not part of this scope.
