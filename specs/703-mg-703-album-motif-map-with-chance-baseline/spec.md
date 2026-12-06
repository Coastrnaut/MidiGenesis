# Feature Specification: Album motif map with chance baseline

**Feature Branch**: `feat/mg-702-765-album-arc` (group branch; feature MG-703, research id R6-099)

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-703 (R6-099) Album motif map with chance baseline. Why: theme T19 (Long-form and album
coherence instruments); informs paper reasons C18-R2, C02-R2 (moves no claim reason). Who: people and agents using the
MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: transformed motif reuse across an album is located
per song and voice and reported against chance, which is what C18-R2 needs before any coverage figure is cited. Basis:
Dai, Zhang and Dannenberg 2020 (doi:10.48550/arXiv.2010.07518); Janssen, van Kranenburg and Volk 2015
(doi:10.5281/zenodo.1418357); Meredith 2023 (doi:10.1007/978-3-031-34732-0_24). Acceptance: planted motif uses of each
type in R6-004-derived albums are found with the right type and place; on songs that never used the motif the reported
coverage stays within the chance band; output is byte-identical on rerun. Failure that must be detectable: a planted
occurrence is missed by type or place, or coverage on unrelated songs exceeds the chance band without being flagged."

## Context

An album declares bible motifs. The existing album metrics count where a motif's interval shape recurs in the top note
of each track, without voices, development types or any sense of how often such a shape would turn up by chance in
that music. A "motif found in 4 of 6 songs" figure is meaningless if a random interval pattern of the same length
would be found in 4 of 6 songs too. Research on repetition structure (Dai et al. 2020) and melodic occurrence finding
(Janssen et al. 2015; Meredith 2023) treats a recurrence as evidence only against a baseline. This feature maps every
occurrence of each bible motif in every song of an album, in every voice, with its type and place, and reports each
coverage figure beside a chance band computed from each song's own interval distribution.

## Clarifications

### Session 2026-12-06

- Q: What does the analysis take as input? → A: Compositions and motif note lists, not composer types, so analysis
  stays below composer in mg_core.
- Q: What is the minimum motif length? → A: 3 pitched notes as in the album metrics; shorter motifs are reported as
  not searchable.
- Q: How does the map relate to the existing album motif recurrence guard? → A: The existing guard stays as the MG-630
  guard; the map adds voices, development types and the chance baseline. It is the album loop's objective (declared
  bible motifs), so E31's primary uses a different, motif-agnostic query of the same library.
- Q: Does the map bring a second motif detector? → A: No: one detector library (R6-019, R6-016); the map only orders
  and counts its occurrences per song and voice.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Locate every motif use by type, song, voice and place (Priority: P1)

An experiment runner asks where each bible motif of an album occurs: in which song, which track and voice, which
section and bar, and as which occurrence type.

**Why this priority**: the place and type of each use is what the album loop and E31 read (acceptance line 1).

**Independent Test**: `core.r6_album_motif_map`.

**Acceptance Scenarios**:

1. **Given** an album built from a frozen R6-004 song into which a bible motif is planted once in each form - exact,
   transposed, inverted, retrograde, re-rhythmed and augmented (a development type) - at known bars, **When** the
   motif map runs, **Then** each planted use is reported with the planted form and type, the planted bar (and the
   section that contains it) and the planted track.
2. **Given** a motif planted only in a lower voice of a track whose upper voice carries other notes, **When** the map
   runs, **Then** the use is found and its voice is named as a lower voice (not the top line).
3. **Given** a bible motif with fewer than 3 pitched notes, **When** the map runs, **Then** the motif is reported as
   `not_searchable` with no coverage figure.
4. **Given** an album track without a song version, **When** the map runs, **Then** the track is reported as
   `not_measured` and excluded from coverage counts.
5. **Given** the same album, **When** the map runs twice, **Then** the two reports are byte-identical.

---

### User Story 2 - Every coverage figure stands beside a chance band (Priority: P1)

A reader of a coverage figure sees whether it is above what random interval patterns of the same length, drawn from
each song's own intervals, would reach.

**Why this priority**: the failure line requires that coverage on unrelated songs never looks like reuse.

**Independent Test**: `core.r6_album_motif_chance`.

**Acceptance Scenarios**:

1. **Given** an album of frozen R6-004 songs that never used a given motif, **When** the map runs, **Then** for that
   motif the observed coverage (songs with at least one whole-motif use) does not exceed the upper end of the chance
   band, and the motif's verdict is `within_chance`.
2. **Given** an album whose songs all carry planted uses of the motif, **When** the map runs, **Then** the observed
   coverage exceeds the chance band and the verdict is `above_chance`.
3. **Given** any song, **When** the chance baseline runs with its fixed seed and 1,000 draws, **Then** the per-song
   chance rate (share of draws with at least one whole-motif use) and the expected chance count are reported, and
   reruns give identical values.
4. **Given** a constructed case where the observed coverage exceeds the band computed from the per-song chance rates,
   **When** the verdict is formed, **Then** it is `above_chance`; when it equals or falls below the band's upper end,
   it is `within_chance` (the verdict is never omitted).

---

### User Story 3 - The motif map from the studio CLI (Priority: P1)

A person or agent runs `midigenesis_ws studio album motif-map --project P --json` and receives the map and the chance
verdicts of the workspace album.

**Why this priority**: every experiment action runs through the studio CLI.

**Independent Test**: `cli.r6_album_motif_map`.

**Acceptance Scenarios**:

1. **Given** a project whose album has two tracks with song versions carrying a planted motif and a bible motif,
   **When** the command runs, **Then** it exits 0 with `result.outcome` `mapped`, and the report lists the uses per
   track with type, voice, section and bar plus the chance verdict per motif.
2. **Given** a project without an album, **When** the command runs, **Then** it fails with `ws.album.none` (exit 7).
3. **Given** an album whose bible declares no motif, **When** the command runs, **Then** it exits 0 with outcome
   `no_motifs` and an empty map.
4. **Given** the Qt-free host with `--input SONG`, **When** the command runs, **Then** it is refused like every album
   command (no persistent store).
5. **Given** the same project, **When** the command runs twice, **Then** the outputs are byte-identical.

### Edge Cases

- A motif occurring several times in one song counts once for coverage; every occurrence is still listed.
- Overlapping finds of the inverted or retrograde query that coincide with a prime find (symmetric motifs) are listed
  once, with the prime form taking precedence.
- Fragments (a part of the motif) are listed but never count as a whole-motif use, in the observed figure and in the
  chance baseline alike.
- A song with fewer than 2 pitched notes in any voice has no interval distribution: its chance rate is reported as
  null and the song is excluded from the band (stated in the report).
- Drum and percussion tracks are never searched.
- An unaltered (exact-form) use over chords other than the motif's own is typed `reharmonised` by the development
  detector (same pitches, other harmony); for a planted exact, inverted or retrograde use either `exact` or
  `reharmonised` is the planted type.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For each bible motif with at least 3 pitched notes, the map MUST list every occurrence in every song with
  a song version: song (album track id), track name, voice, section label (when the song declares sections), bar,
  beat, last bar, form (`prime`, `inverted`, `retrograde`), occurrence type (the development detector's type: exact,
  reharmonised, transposed, augmented, diminished, varied, re_rhythmed, fragmented) and transposition in semitones.
- **FR-002**: The search MUST cover every voice of every pitched track (the all-voices search of the shared detector
  library) and MUST use only the shared detector library: inverted and retrograde uses are found by querying the
  library with the inverted or retrograde motif, never by a separate matcher.
- **FR-003**: A whole-motif use is any occurrence whose type is not `fragmented`; per motif and song the map MUST report
  whole-motif use count, fragment count and counts per form and type.
- **FR-004**: Per song and motif, the chance baseline MUST draw 1,000 interval patterns of the motif's length (motif
  notes minus one intervals), each interval drawn independently from the song's own interval distribution
  (consecutive pitch intervals within each voice line of its pitched tracks), keep the motif's rhythm, search each
  draw with the same forms and counting rule, and report the chance rate (share of draws with at least one whole-motif
  use) and the mean whole-motif uses per draw. Draws are seeded (default seed 20261203, derived per song and motif)
  and reproducible.
- **FR-005**: Per motif, coverage MUST be reported as songs with at least one whole-motif use over songs searched, next
  to the chance band: expected count (sum of chance rates) and the band's upper end, the smallest count whose
  probability of not being exceeded under independent per-song chance rates is at least 0.95. The verdict MUST be
  `above_chance` when the observed count exceeds the upper end, else `within_chance`; `not_searchable` motifs and
  albums with no searched song carry no verdict but a stated reason.
- **FR-006**: Per song and motif the report MUST say whether a whole-motif use was found and whether the song's chance
  rate is at most 0.05 (`found_above_chance`), so no single-song find is read as reuse when chance finds it often.
- **FR-007**: `midigenesis_ws studio album motif-map` MUST expose the map (`--album TOKEN` to address an earlier album
  revision, default the head) with outcomes `mapped` and `no_motifs`, side effect `read`, the studio envelope, a
  closed parameter schema and a command-catalogue entry; existing error codes only (`ws.album.none`,
  `ws.album.token`, `ws.album.bible`).
- **FR-008**: Output MUST be byte-identical on rerun.
- **FR-009**: Offline only: no provider, no network, no process launch; the command writes nothing; the report carries
  no credentials, personal data or local paths. The analysis stays in the Qt-free core and takes songs and motif note
  lists, not album types.
- **FR-010**: Every coverage figure and verdict MUST be described as a measurement against chance, never a quality
  judgement.
- **FR-011**: Evidence: the named tests' logs and the golden motif-map JSON under `.autonomy/evidence/MG-703/`; test
  line `ctest --preset windows-msvc-release -R "^(core\.r6_album_motif_map|core\.r6_album_motif_chance|cli\.r6_album_motif_map)"`.

### Key Entities

- **Motif occurrence**: song, track, voice, section, bar, beat, last bar, form, type, semitones.
- **Song-motif cell**: whole uses, fragments, per-form and per-type counts, chance rate, chance mean, found,
  found_above_chance.
- **Motif coverage**: songs searched, songs with a use, expected chance count, band upper end, verdict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 planted uses (exact, transposed, inverted, retrograde, re-rhythmed, augmented) are found with the
  planted form or type and the planted bar; the lower-voice plant is found in a lower voice.
- **SC-002**: On an album of at least 4 unrelated frozen songs, the observed coverage of an unused motif is at most the
  band's upper end and the verdict is `within_chance`; on the all-planted album the verdict is `above_chance`.
- **SC-003**: Two runs of the map (core and CLI) are byte-identical (0 differing bytes).
- **SC-004**: 100% of coverage figures in a report carry a chance band and a verdict or a stated reason.
- **SC-005**: A map of an album of 4 frozen songs and 2 motifs (1,000 chance draws each) completes in under 60 s on the
  Release build, so every test stays within its time limit.

## Assumptions

- Bible motifs are MGL motif bodies (pitches and rhythm) as the album stores them.
- Songs are album tracks with a song version; tracks without one are `not_measured`.
- The 0.95 band and the 0.05 single-song rate are fixed reporting conventions, not tuned thresholds.
- Offline only, zero outbound connections, 0 USD.
