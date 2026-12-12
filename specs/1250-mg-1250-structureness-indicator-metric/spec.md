# Feature Specification: Structureness indicator metric

**Feature Branch**: `feat/mg-1248-1252-metrics` (group of MG-1248..MG-1252; spec folder
`specs/1250-mg-1250-structureness-indicator-metric`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1250 (backlog group PG-26, source keys G-03 and CX015-0218; nearest MG-266). Scope: evaluate_metrics
reports the structureness indicator SI (short/mid/long) over the self-similarity matrix. Acceptance: AC-1
metrics_catalog lists the metric with its definition and the literature source [pass: catalog golden / fail: metric
missing]; AC-2 evaluate_metrics gives the expected value on a planted fixture [pass: AABA planted form vs shuffled
bars: SI higher for AABA / fail: repeated block coverage reused]. Literature: structureness indicator of Wu and Yang
2020, "The Jazz Transformer on the Front Line", arXiv:2008.01307, Sec 5.4 and Table 2 (SI over the fitness scape plot
of a self-similarity matrix); also used by "From Words to Music" 2023, arXiv:2304.08953, Sec 3.3. The fitness measure
is the audio-thumbnailing fitness of Muller, Grosche and Jiang 2011/2013 (score and coverage of a segment's
repetitions, combined by their harmonic mean). Both sources are recorded in
`docs/lab/engineering/rounds/round6/style-bands-sources.json` (no registry metric computes SI).

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions), recorded as a lead-reviewable decision.

- Q: Should SI be one metric with three parts or three separate metrics? → A: Three metrics (short, mid, long), because a registry metric carries one value; FR-001.
- Q: What time scales in bars replace the published second-based windows? → A: Short 2-4 bars, mid 5-8 bars, long 9-16 bars (about 2 s per bar maps 3-8 s, 8-15 s and 15 s+); Edge Cases.
- Q: When does a candidate block count as a repetition of the segment? → A: When its mean diagonal similarity is at least 0.75, accepted greedily by similarity without overlaps; FR-004.
- Q: What bounds the cost on very long songs? → A: Only the first 256 bars are analysed and the explanation says so when the cap applies; Edge Cases.
- Q: Which category do the metrics belong to? → A: Longform (song structure), family `literature`; FR-001.

## User Scenarios & Testing *(mandatory)*

The users are a person or agent reading the metric vector through `evaluate.metrics`, and a researcher comparing the
repetition structure of generated songs with published SI values.

### User Story 1 - See how strongly a song repeats at short, medium and long time scales (Priority: P1)

A person wants three numbers that say whether the song contains a segment that is repeated well and often, at the
scale of a few bars, of a phrase, and of a section, as the published SI does.

**Why this priority**: it is the feature (AC-2); the existing form metrics measure exact repeated block coverage and
mean similarity, not the best segment's fitness at a given scale.

**Independent Test**: a planted 16-bar AABA song (A and B four bars each, every bar with its own pitch-class content)
and the same 16 bars in a fixed shuffled order, measured through `evaluate.metrics`.

**Acceptance Scenarios**:

1. **Given** the planted AABA song, **When** it is measured, **Then** `form.structureness_short` is known with value
   2/3 (the 4-bar A segment repeats twice with similarity 1 and covers 8 of 16 bars beyond itself) (AC-2 pass).
2. **Given** the shuffled-bar version, **When** it is measured, **Then** `form.structureness_short` is 3/8 (bars 1-4 recur at bars
   10-13 with 3 of 4 bars equal, similarity 0.75 at the threshold, coverage 1/4), lower than for AABA (AC-2 pass).
3. **Given** the AABA song, **When** the existing `form.repeated_block_coverage` value is read, **Then** the SI value
   is not that value, and the SI explanation names the best segment and its repetitions (AC-2 planted failure: an
   implementation that reused repeated block coverage would fail scenario 1).
4. **Given** a song too short for a time scale (fewer than twice the scale's shortest segment in bars), **When** it is
   measured, **Then** that scale's SI is unknown with the reason.

---

### User Story 2 - Find the metrics and their source in the catalog (Priority: P1)

**Why this priority**: AC-1.

**Independent Test**: the catalog golden lists the three ids with formula and source.

**Acceptance Scenarios**:

1. **Given** the registry, **When** the catalog golden is generated, **Then** it lists `form.structureness_short`,
   `form.structureness_mid` and `form.structureness_long` with the bar feature, the similarity, the fitness formula,
   the scale ranges and a source naming Wu and Yang 2020 (arXiv:2008.01307) and the Muller fitness (AC-1 pass); the
   golden check fails when an entry is missing (AC-1 planted failure).
2. **Given** `metrics.catalog`, **When** it lists every metric, **Then** each id appears once.

### Edge Cases

- Silent bars have an all-zero feature; their similarity to any bar is 0, so silence never counts as repetition.
- Time scales in bars: short 2-4, mid 5-8, long 9-16 bars (the published 3-8 s, 8-15 s and 15 s+ windows mapped to
  bars at about 2 s per bar).
- A segment's repetitions never overlap the segment or each other.
- Bars follow the meter map, so a meter change does not misalign bars.
- Transposition changes chroma but not chroma similarity between bars, so SI is unchanged.
- Long songs: the work grows with the number of bars cubed; songs are capped at the first 256 bars, and the cap is
  stated in the explanation when it applies.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The registry MUST include `form.structureness_short`, `form.structureness_mid` and
  `form.structureness_long` in family `literature`, category Longform, kind descriptor, version 1.
- **FR-002**: Each bar MUST get a 12-bin pitch-class profile: the time each pitch class of a pitched (non-drum) note
  sounds inside the bar.
- **FR-003**: The self-similarity of two bars MUST be the cosine similarity of their profiles, 0 when either is
  silent.
- **FR-004**: For a segment of length l bars starting at bar s, candidate repetitions start at every bar t with
  |t - s| >= l and t + l <= N; a candidate's similarity is the mean of the l diagonal similarities. Candidates are
  accepted greedily in descending similarity (ties: earlier t) when the similarity is at least 0.75 and the candidate
  overlaps neither the segment nor an accepted repetition.
- **FR-005**: With k accepted repetitions: score = mean similarity of the accepted repetitions, coverage = k * l / N,
  fitness = 2 * score * coverage / (score + coverage), and 0 when k = 0.
- **FR-006**: SI of a scale MUST be the maximum fitness over every start s and every length l in the scale's range
  with 2 * l <= N, where N is the number of bars, capped at the first 256 bars (the explanation states the cap when
  it applies); raw = normalized = SI; confidence = min(1, N / 32).
- **FR-007**: Unknown, with reason, when the song has no pitched note or N < 2 * (shortest length of the scale).
- **FR-008**: The explanation MUST name the best segment (start bar, length), the number of repetitions, score and
  coverage.
- **FR-009**: Registry entries MUST carry formula, units, direction (more and better-matching repetition at this
  scale; not "better"), advisory range 0.2-0.7, scope, confidence, unknown conditions, overlap
  (`shared-input: form.repeated_block_coverage, form.self_similarity_mean`), fixture, and a source naming Wu and Yang
  2020 arXiv:2008.01307 Sec 5.4 and Muller et al. fitness, stating the symbolic bar-chroma adaptation.
- **FR-010**: All metric surfaces pick the metrics up from the registry; validity cards and relation declarations
  exist; existing metric values unchanged; Qt-free core, offline.

### Key Entities

- **Bar profile**: 12 pitch-class durations per bar.
- **Self-similarity matrix**: bar-by-bar cosine similarity.
- **Segment fitness**: score, coverage and their harmonic mean for one segment.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted AABA song SI-short is exactly 2/3; on the shuffled-bar song it is 3/8.
- **SC-002**: SI-short of the AABA song differs from its `form.repeated_block_coverage` value.
- **SC-003**: The catalog golden lists the three metrics with definition and publication; removal fails the check.
- **SC-004**: Existing metric values are unchanged on the reference fixtures.

## Assumptions

- Bars stand in for the published time windows (symbolic adaptation); the published SI uses chroma of audio frames,
  here pitch-class durations per bar play that role.
- The acceptance threshold 0.75 replaces the published optimal path-family search over a thresholded matrix: bars are
  already aligned, so a diagonal block mean is used.
- Shared group decisions as in MG-1248.
