# Feature Specification: Album near-duplicate guard controls (MG-2704, extends MG-746)

**Feature Branch**: `feat/r7-g145-album` (group R7-G145; no branch of its own)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2704 (extends passed MG-746, rule-8 residual): an opt-in controls section for the album near-duplicate guard (`studio album duplicates --controls`, report mg.album.duplicates.controls/1) with palette comparison per pair, a within-collection baseline, robustness probes (transposition, time scaling, mode change) with a miss rate, and mask-specificity proof; the default MG-746 report stays byte-identical."

## Context

MG-746 (passed) flags near-duplicate passages between the songs of an album after masking declared bible-motif uses.
The full review of R8-431 left these residual asks: compare instrument palettes across album tracks (AC-1); show the
guard is robust to time scaling and mode change, measure a miss rate and a within-collection baseline (AC-2); prove the
mask removes only the declared uses and leaves unrelated copies detectable (AC-3, AC-4 first part). This feature adds
those as an opt-in, read-only controls section. Screening against approved external reference songs, similarity-banded
motif development plans and threshold recalibration are out of scope (proposed split, see Assumptions).

## Clarifications

### Session 2026-12-22

- Q: How does the time-scale probe treat the tempo map and sections? → A: Note onsets and durations are doubled in ticks, tempo and meter events stay as they are, and declared sections double their start bar and length (4/4 or any meter: twice the ticks is twice the bars); the probe sounds half as fast.
- Q: Are the album's bible motifs masked when a probe pair is compared? → A: No. Probes measure the detector alone, so a probe pair {source, probe} runs the guard with no declared motifs; only the unrelated-copy control uses the album's motifs.
- Q: Where is the unrelated passage copied for the mask control? → A: The notes of the first span (declared section, else 8 bars) of the first pitched track (in track order) of the first measured song that holds no masked note, at least 16 notes and, in at least one representation with a span threshold, at least 8 distinct elements (the guard's minimum number of distinct elements for a span, so it can compare it; a span of repeated chords cannot be) are copied into a new track appended to a copy of the second measured song, starting at the first span of that song long enough to hold them (onsets keep their offsets); the guard then runs over the album with that copy in place of the second song.
- Q: How is a probe that came out equal to its source counted? → A: It is reported with outcome `probe_unchanged` and counted as missed in its kind's miss rate (the conservative reading); it is never counted as caught.
- Q: Which songs take part in the probes when some tracks have no song version? → A: Only measured songs; songs with no pitched notes give `not_applicable` rows with a reason and are left out of the count.

### Session 2026-12-23

- Q: Where do the declared motif uses come from? → A: From the MG-703 album motif map, unchanged (FR-009); repair from the independent reader (reader acac, 2026-12-23, guard-controls.md CHK021).
- Q: Should the clarification about the copied passage name a code constant? → A: No: it says "the guard's minimum number of distinct elements for a span" (reader acac, 2026-12-23, requirements.md #1 and #16).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Check the guard on my own album (Priority: P1)

A person assembling an album asks for the duplicate report with controls. Besides the MG-746 pairs, they see, for each
kind of planted copy (transposed, time-scaled, mode-changed) made from their own songs, whether the guard caught it and
the miss rate per kind, so they know how far to trust a "clear" verdict on this album.

**Why this priority**: a clear verdict is only useful when the person can see the guard catches disguised copies of these
very songs.

**Independent Test**: run `studio album duplicates --controls --json` on an album of fixture songs; the controls section
lists one probe per measured song and kind with caught or missed and a miss rate per kind.

**Acceptance Scenarios**:

1. **Given** an album with at least one measured song, **When** the person runs `album duplicates --controls`, **Then**
   the report holds a probe for every measured song and each of the three kinds, each marked caught or missed with the
   flags that caught it, and a miss rate per kind equal to missed / probes.
2. **Given** the same album, **When** the person runs `album duplicates` without `--controls`, **Then** the output is
   byte-identical to the MG-746 output of the same revision (no controls section).
3. **Given** a planted fault where a probe kind leaves the song unchanged instead of transforming it, **When** the
   controls are checked, **Then** the test rejects it (the probe must differ from its source song).

---

### User Story 2 - See how close my songs are to each other normally (Priority: P2)

The person sees, per representation, the count, median and maximum whole-song resemblance of the album pairs that raised
no flag (the within-collection baseline), and for every flag its margin over that maximum.

**Why this priority**: a flag means more when the person can see how far it sits above the album's ordinary resemblance.

**Independent Test**: on an album with one planted copy pair, the baseline excludes the flagged pair and each flag
carries `value - baseline max`.

**Acceptance Scenarios**:

1. **Given** an album of four unrelated songs and one planted copy, **When** controls run, **Then** the baseline counts
   only the pairs whose verdict is clear and every flag's margin equals its value minus that representation's baseline
   maximum.
2. **Given** an album where every pair is flagged, **When** controls run, **Then** the baseline count is 0 and median,
   maximum and margins are null (unknown, never 0).

---

### User Story 3 - Compare instrument palettes (Priority: P2)

Per album pair the person sees the instrument programs both songs use, those only one uses, whether each has a drum
kit, and a palette overlap value, as advice beside the duplicate verdict.

**Why this priority**: two songs with the same instruments may sound alike even when their notes differ (AC-1).

**Independent Test**: two fixture songs with known programs give the expected shared / only-a / only-b lists and
overlap value.

**Acceptance Scenarios**:

1. **Given** songs A (programs 0, 33) and B (programs 0, 48, drums), **When** controls run, **Then** the pair shows shared
   [0], only_a [33], only_b [48], drums a false, b true, overlap 1/3.
2. **Given** a pair where neither song has a pitched track, **When** controls run, **Then** the overlap is null.

---

### User Story 4 - Trust the motif exemption (Priority: P3)

The person sees, per measured song, how many notes the mask removed and how many notes lie inside declared motif uses,
and a control in which an unrelated copy of a passage outside the masked spans is planted and still caught.

**Why this priority**: the exemption must hide only intended reuse, never real copying (AC-3).

**Independent Test**: on an album declaring a bible motif, removed notes equal the notes inside declared uses per song,
and the planted unrelated copy is flagged after masking.

**Acceptance Scenarios**:

1. **Given** an album with a declared motif used in two songs, **When** controls run, **Then** for each song
   `removed == inside_uses` and `mask_exact` is true.
2. **Given** a planted fault where the mask removes one note outside a declared use, **When** the check runs, **Then**
   `mask_exact` is false for that song and the test rejects it.
3. **Given** the masked album, **When** an unrelated passage (outside every masked span) of one song is copied into
   another, **Then** the guard still flags that pair (`unrelated_copy_caught` true).

### Edge Cases

- Fewer than two measured songs: the MG-746 verdict is `too_few_songs`; probes still run per measured song (a probe pair
  is source + copy), the baseline and palette pairs are empty.
- A track without a song version: listed as not measured, no probe, no palette row.
- A song with only drum tracks: probes are reported `not_applicable` with a reason (no pitched notes to transform).
- A song whose key is not major: the mode-change probe raises the minor third, sixth and seventh by a semitone instead.
- No declared bible motif: the mask-specificity rows show 0 removed and 0 inside, and the unrelated-copy control still
  runs.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio album duplicates` MUST accept `--controls`; without it the output MUST be byte-identical to MG-746
  for the same revision.
- **FR-002**: With `--controls` the command MUST add a `controls` object with schema `mg.album.duplicates.controls/1`
  holding the sections `palette`, `baseline`, `probes` and `mask`, plus a statement that the controls are advice and
  change nothing. The command's `outcome` stays the MG-746 verdict; the controls never change it.
- **FR-003**: `palette` MUST list, per album pair in album order, the GM programs of the pitched tracks of each song as
  `shared`, `only_a`, `only_b`, drum-kit presence per side, and `overlap` = shared / union (null when the union is empty).
- **FR-004**: `baseline` MUST give per representation (interval, contour, onset) the count, median and maximum of the
  whole-song resemblance over pairs whose MG-746 verdict is clear (median of an even count: the mean of
  the two middle values; values rounded to 6 places; unknown comparisons skipped), and every flag of the MG-746 report MUST be listed
  with its margin = value - that representation's baseline maximum (null when the baseline is empty).
- **FR-005**: `probes` MUST hold, for every measured song with pitched notes and each kind `transpose` (+5 semitones on
  pitched tracks), `time_scale` (every onset and duration doubled in ticks, tempo and meter events unchanged, declared sections doubled in start bar and length) and
  `mode_change` (relative to the song key: in major, pitch classes of the major third, sixth and seventh lowered one
  semitone; otherwise the minor third, sixth and seventh raised one semitone; pitched tracks only), the outcome of the
  unchanged MG-746 guard on the two-song album {source, probe} with no declared motifs: `caught` (any flag) or `missed`, with the flag kinds and
  representations, and per kind the probe count and miss rate = missed / count.
- **FR-006**: Each probe MUST differ from its source song in at least one note; a probe equal to its source MUST be
  reported with outcome `probe_unchanged`, counted as missed in its kind's miss rate, never as caught. Songs with no
  pitched notes give `not_applicable` rows with a reason and are left out of the count.
- **FR-007**: `mask` MUST give per measured song the notes removed by the MG-746 mask and the notes inside declared
  whole uses, and `mask_exact` = (removed == inside); and one unrelated-copy control: a passage of the first measured
  song outside every masked span (the first span, over its pitched tracks in order, that holds no masked note, at least 8 distinct elements in a representation with a span threshold and at least 16
  notes) copied into a new track appended to a copy of the second measured song, starting at the first span of that
  song long enough to hold it, run through the guard with the album's motifs, reported `caught` or `missed` (`not_applicable` with a
  reason when no such passage exists or fewer than two songs are measured).
- **FR-008**: The controls MUST NOT change any song, album, order or workspace revision, and MUST NOT reorder tracks
  (read-only, advice only).
- **FR-009**: The controls MUST use only the MG-746 guard, mask and the shared detector library for every comparison
  (no new sequence-matching code), add no metric registry row, make no provider call and be deterministic: two runs give
  byte-identical output. The declared motif uses come from the MG-703 album motif map, unchanged.
- **FR-010**: MG-746 thresholds, detector, mask and its default report MUST stay unchanged; the core part stays Qt-free.

### Key Entities

- **Controls report** (`mg.album.duplicates.controls/1`): palette rows, baseline, probe rows with miss rates, mask rows
  and the unrelated-copy control.
- **Probe**: a planted copy of one measured song (kind, source song id, outcome, flags).
- **Palette row**: one album pair's program sets, drum presence and overlap.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the four frozen fixture songs, 100% of transpose and time-scale probes are caught; the mode-change miss
  rate is reported as measured (any value from 0 to 1) and stated in the test log.
- **SC-002**: The default `album duplicates` output of a fixture revision is byte-identical with and without the new code
  path (`--controls` absent).
- **SC-003**: Every planted fault named in the tests (unchanged probe, flagged pair counted in the baseline, mask removing
  a note outside a use, unrelated copy masked away) is rejected by the check program.
- **SC-004**: Two runs of `album duplicates --controls` on the same revision give byte-identical output.
- **SC-005**: The command completes on a four-song fixture album in under 60 seconds on the development machine.

## Assumptions

- The probes run the unchanged MG-746 guard; their miss rate is a property of this guard on this album, not a general
  claim and not a quality judgement.
- Mode change uses only the song's initial key (key changes are not followed); this is stated in the report.
- Proposed split (not built here): screening against approved external reference songs (needs an approved reference
  set), similarity-banded motif development plans across sections and tracks (R8-431 AC-4), threshold calibration with
  intended-reuse decisions across album tracks.
- Tests: `core.album_dup_controls` (core check program) and `cli.album_dup_controls` (the real studio binary).
