# Feature Specification: Cross-track album metrics

**Feature Branch**: `feat/mg-630-album-metrics` (spec directory `specs/630-mg-630-cross-track-album-metrics`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-630 Cross-track album metrics: Measure album motif recurrence across tracks
(transposed or inverted) and the energy, tempo and density curves across the track list (research EP-9). Acceptance:
An album motif reused in at least 2 tracks of a fixture EP is detected; curves match hand-computed values. Preserve
existing functionality and approved Round 4 decisions."

## Context and evidence

- Research proposal EP-9 (`docs/lab/engineering-plan.md`): cross-track metrics - album motif recurrence across tracks;
  energy, tempo and density curves across the track list. Acceptance there: "detects an album motif reused (transposed
  or inverted) in at least 2 tracks of a fixture EP".
- Production strategy 4.4 (`docs/lab/production-strategy.md`): album checks need "a cross-track motif metric" and the
  energy, tempo and density curve across tracks.
- Pilot P0 (`docs/lab/ep-pilot/REPORT.md` and `build.py`): an interval-sequence search (prime, inversion, retrograde,
  retrograde inversion; transposition- and rhythm-invariant) found the album motifs in every one of the 4 tracks; the
  report recommends it as the first version of the cross-track motif metric.
- Song-craft register (`docs/round5/research/song-craft-register.md`, MG-630 row): S1112 (album arcs are computable
  from track features); no primary study of cross-track motif recurrence was found; one EP only.
- MG-629 (predecessor, branch `feat/mg-629-album-layer`, about to merge): the album model, bible motifs as MGL THEME
  bodies, per-track readings (bar-weighted plan ENERGY, notes per second, mean velocity, combined energy), the arc
  check and the `album` CLI. MG-615: MGL THEMEs and PHRASEs played by a track become project motifs and their notes
  carry the played theme's id.

## Clarifications

### Session 2026-12-03

Answered autonomously with documented, reversible defaults (Round 5 agent rules); no owner approval is implied.

- Q: Should the album values be appended to the per-song metric catalogue or kept as a separate album-scope list? → A: A separate versioned album list (`mg.album.metrics/1`, ids prefixed `album.`); the per-song catalogue computes one song at a time and its count is pinned by other tests, so it stays unchanged.
- Q: How are motif hits counted when windows overlap or a theme loops? → A: Every start position of a matching run counts (as in the P0 prototype); the album decision uses the number of tracks with at least one hit, which looping cannot inflate.
- Q: What values does a track without a song version contribute to the curves? → A: Its planned energy and tempo (MG-629 planned readings, marked "planned"); plan energy and density are absent, and it is listed as not searched for motifs.
- Q: When is a step between neighbours "flat" in the direction string? → A: When the absolute difference is at most 1e-9 (exact equality up to rounding); no musical tolerance band is applied, because the arc check already owns the margin.
- Q: Are the metrics stored in the workspace? → A: No; they are recomputed on demand from the stored album and the song versions it references, so they never become stale and the command is read-only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See where the album motifs recur (Priority: P1)

A person (or Claude Code over the CLI) producing an album wants to know whether the bible's motifs actually appear in
the produced tracks, in which tracks, and in which form (as written, transposed, inverted, reversed), so that album
identity is checked from the notes rather than assumed from the plan.

**Why this priority**: It is the missing album check named in the production strategy and the EP-9 acceptance.

**Independent Test**: Compile the 4 fixture EP plans, measure the album, and confirm that each bible motif is reported
in the tracks where the plans state it (BEACON in tracks 1, 3 and 4; TIDE in all 4), with the stated forms.

**Acceptance Scenarios**:

1. **Given** the fixture EP (4 tracks, bible motifs BEACON and TIDE), **When** the album metrics are measured,
   **Then** BEACON and TIDE are each reported as recurring (found in at least 2 tracks), with per-track counts by form.
2. **Given** a track that states a motif transposed (for example TIDE up 2 semitones), **When** measured, **Then** the
   hit is counted as the prime form with its transposition in semitones.
3. **Given** a track that states a motif inverted around an axis (and possibly transposed), **When** measured,
   **Then** the hit is counted as the inversion form.
4. **Given** a track that states a motif augmented (all durations doubled), **When** measured, **Then** the hit is
   counted and its rhythm is labelled "scaled"; an unchanged rhythm is "exact"; any other rhythm is "free".
5. **Given** an album with only one track stating a motif, **When** measured, **Then** the motif is reported as found
   in 1 track and not recurring.

---

### User Story 2 - Read the energy, tempo and density curves across the track list (Priority: P1)

The person wants the curves of energy, plan energy, tempo and density (notes per second) across the album order, with
the step between neighbours, the direction pattern, the peak and trough positions and the range, so they can see the
album's shape at a glance and compare it with the arc template.

**Why this priority**: Second half of the EP-9 acceptance ("curves match hand-computed values").

**Independent Test**: For the fixture EP in its stored order, the plan-energy curve equals the hand-computed
bar-weighted values (0.516667, 0.779167, 0.820833, 0.464706 in album.json order) and the tempo curve equals
84, 124, 116, 92; for a synthetic album with known note counts the density curve equals hand-computed notes per second.

**Acceptance Scenarios**:

1. **Given** an album whose tracks have readings, **When** the curves are measured, **Then** each curve lists one value
   per track in album order, the differences between neighbours, a direction string (u, d or = per step), the peak and
   trough positions (first on ties) and the range.
2. **Given** a track without a produced song version, **When** measured, **Then** its density and plan-energy values
   are absent (not zero), the curve says so, and steps touching it are not computed.

---

### User Story 3 - Get the metrics from the CLI as text or JSON (Priority: P2)

The person runs `midigenesis_ws album metrics <workspace>` (optionally `--json`) to get the motif recurrence and the
curves for the stored album, read-only.

**Why this priority**: Makes the metrics usable by people and by Claude Code; the core computation is P1.

**Independent Test**: In the CLI process test, after the existing album flow, `album metrics --json` returns the motif
table and the curves and changes nothing in the workspace.

**Acceptance Scenarios**:

1. **Given** a workspace with an album, **When** `album metrics` runs, **Then** it prints the motif table and curves
   and exits 0 without writing.
2. **Given** a workspace without an album, **When** `album metrics` runs, **Then** it refuses with the same error as
   `album check`.

### Edge Cases

- A bible motif with fewer than 3 pitched notes (fewer than 2 intervals) is not searched: it is reported as
  "too short" rather than matched everywhere.
- A bible motif whose intervals are symmetric (its inversion equals its retrograde, or its prime equals its retrograde
  inversion) produces hits in two forms at the same place; both are counted and the report notes the coincidence by
  listing both forms.
- Rests inside a motif are ignored for pitch matching; they only lengthen the gap before the next note for rhythm.
- Drum tracks are not searched (pitches there are drum sounds).
- Polyphonic tracks are reduced to their top note per onset before searching.
- An album with no tracks, or no bible motifs: curves are empty / the motif table is empty; nothing fails.
- A track with no song version: it is listed as not searched for motifs.
- Very long tracks: the search is linear in notes times motif length and bounded by the score note limit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST search every bible motif in every produced track of the album, in four forms: prime,
  inversion, retrograde and retrograde inversion, at any transposition.
- **FR-002**: Pitch matching MUST be exact in semitone intervals (chromatic); a hit is a run of consecutive notes of a
  searched line whose successive intervals equal the form's intervals. Rhythm MUST NOT affect whether a hit is found;
  each hit MUST be labelled "exact" (same inter-onset times as the motif at the score's resolution), "scaled" (all
  inter-onset times multiplied by one common factor, e.g. augmentation) or "free" (anything else).
- **FR-003**: The searched lines MUST be each non-drum track of a song version, reduced to its highest note per onset.
- **FR-004**: Each hit MUST record the track, the song track, the start time, the form, the transposition in semitones
  (relative to the form anchored on the motif's first pitch), the rhythm label and the played-theme id carried by the
  first note (MG-615 tag, empty when the notes were not from a THEME).
- **FR-005**: For each motif the system MUST report per album track: whether searched, hit counts per form and per
  rhythm label, and the played-theme ids; and per album: the number of tracks containing the motif and whether it
  recurs (found in at least 2 tracks).
- **FR-006**: The system MUST report the curves energy (combined, MG-629), plan energy, tempo and density (notes per
  second) in album order, each with its values, neighbour differences, direction string, peak and trough positions and
  range; absent values MUST stay absent.
- **FR-007a**: Hits MUST be counted at every matching start position; recurrence MUST be decided by the number of tracks with at least one hit.
- **FR-007b**: Steps between neighbours MUST be "=" when the absolute difference is at most 1e-9, "u" when rising, "d" when falling.
- **FR-007**: The system MUST report album-level summary values: share of tracks containing at least one bible motif,
  number of recurring motifs, and per curve the number of direction changes.
- **FR-008**: All values MUST be labelled guards/descriptors, never quality scores, and listed with their definitions
  in a versioned album metric list.
- **FR-009**: The computation MUST be deterministic, read-only and part of the Qt-free, network-free core.
- **FR-010**: The CLI MUST offer `album metrics <workspace> [--json]`, read-only, refusing like `album check` when no
  album exists.
- **FR-011**: Existing MG-629 behaviour (schema, readings, arc check, sequencing, export) MUST NOT change.

### Key Entities

- **Motif shape**: a bible motif's pitches, intervals and inter-onset lengths, derived from its MGL body.
- **Motif hit**: one occurrence of a motif form in a searched line (see FR-004).
- **Motif recurrence**: per motif, per-track results and the album summary.
- **Album curve**: one named series over the album order with its derived descriptors.
- **Album metrics report**: schema id, album order, motif recurrences, curves and summary values.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the fixture EP, both bible motifs are reported as recurring; BEACON is found in tracks 1, 3 and 4 and
  TIDE in all 4 tracks, with the forms stated in the plans (BEACON inversion in tracks 1 and 3, BEACON scaled rhythm in
  track 4, TIDE scaled rhythm in track 2); track numbers are the fixture file numbers, and the per-motif, per-track
  oracle (expected forms, rhythm labels and tags) is the motif oracle table in research.md.
- **SC-002**: The plan-energy and tempo curves of the fixture EP equal the hand-computed values to 1e-6; on a synthetic
  album with known notes, the density and combined-energy curves equal hand-computed values to 1e-6, and the
  differences, directions, peak, trough and range match (hand values, formulas and tolerances written out in
  research.md, "Hand-computed oracle" sections).
- **SC-003**: On a synthetic line with known motif placements, hit counts per form and rhythm label equal the hand
  count exactly, and a line without the motif yields zero hits.
- **SC-004**: Measuring the 4-track fixture EP completes in well under one second on the build host.
- **SC-005**: All existing album tests keep passing unchanged.

## Assumptions

- Chromatic interval matching suffices for MGL plans because MGL TRANSPOSE and INVERT are chromatic; diatonic (tonal)
  transposition, ornamented or fragmented restatements are not matched (documented limitation; future work).
- Rhythm is not used to accept or reject a hit (as in the P0 prototype); it is only labelled.
- The album metrics are a separate album-scope list rather than entries of the per-song metric catalogue, because the
  per-song catalogue computes one song at a time (decision recorded in clarifications).
- The predecessor MG-629 is not yet recorded; this feature builds on its branch (divergence note).
- The feature adds no UI (CLI and core only), so keyboard access is unchanged; the output holds only musical
  values, track ids and theme names (no personal data, prompts or transcripts).
- No provider calls, no persistence of the metrics (they are recomputed from the stored album and song versions).
- Tracks without a song version use their planned energy and tempo (marked planned).
