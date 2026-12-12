# Feature Specification: Measured swing ratio metric

**Feature Branch**: `feat/mg-1248-1252-metrics` (group of MG-1248..MG-1252; spec folder
`specs/1252-mg-1252-measured-swing-ratio-metric`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1252 (backlog group PG-28, source keys G-05 and CX015-0218; nearest MG-039, MG-232). Scope:
evaluate_metrics reports the measured swing ratio (long/short eighth duration ratio) of notes. Acceptance: AC-1
metrics_catalog lists the metric with its definition and the literature source [pass: catalog golden / fail: metric
missing]; AC-2 evaluate_metrics gives the expected value on a planted fixture [pass: export swung at 0.66 -> measured
ratio near 2:1 within tolerance / fail: value read from metadata]. Literature: Nelias et al. 2022, "Downbeat delays
are a key component of swing in jazz", Communications Physics, doi:10.1038/s42005-022-00995-z, Fig. 1-2 and p. 3
(swing ratio = duration of the first, long eighth over the second, short eighth of a beat; most soloists below 1.5,
not the textbook 2:1), recorded in `docs/lab/engineering/rounds/round6/style-bands-sources.json`.

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions), recorded as a lead-reviewable decision.

- Q: Is the swing ratio measured from onsets or from note lengths? → A: From onsets (inter-onset times), as the published measure; release times are ignored; Edge Cases.
- Q: Which summary statistic combines the eighth pairs? → A: The median, robust to a few odd pairs; FR-003.
- Q: Which window counts as the off-beat eighth of a pair? → A: An onset between 40% and 80% of the beat, the only onset inside the beat; beat onsets within one twelfth of a beat; Edge Cases.
- Q: How does the planted test reach "exported" notes? → A: Product swing (ratio 0.66), standard MIDI writer, then the standard MIDI reader; the metric runs on the read-back song; Assumptions.
- Q: What tolerance is "near 2:1"? → A: 0.1 around 2.0, covering the tick rounding (317/163 = 1.945); SC-001.

## User Scenarios & Testing *(mandatory)*

The users are a person or agent reading the metric vector through `evaluate.metrics`, and a researcher comparing the
swing of exported songs with measured jazz swing ratios.

### User Story 1 - Measure how swung the eighth notes actually are (Priority: P1)

A person who asked for swung eighths wants the ratio that is really in the notes, measured from the note timing, not
the setting that was requested, so a lost or doubled swing shows up.

**Why this priority**: it is the feature (AC-2); today the only swing number is the declared `analysis.swing`
metadata used to deswing the grid, never measured.

**Independent Test**: a straight-eighths song is swung by the product's eighth-pair swing at ratio 0.66, written as a
standard MIDI file and read back; the read-back song is measured through `evaluate.metrics`.

**Acceptance Scenarios**:

1. **Given** the swung and exported song, **When** it is measured, **Then** `rhythm.measured_swing_ratio` is known
   and within 0.1 of 2.0 (exactly 317/163 at 480 ticks per beat) (AC-2 pass).
2. **Given** the straight (unswung) song with metadata `analysis.swing` = 0.66, **When** it is measured, **Then** the
   value is 1.0 (AC-2 planted failure: an implementation that read the metadata would report about 2 and fail).
3. **Given** the swung song with metadata `analysis.swing` = 0.5, **When** it is measured, **Then** the value is still
   within 0.1 of 2.0.
4. **Given** a song with fewer than four measurable eighth pairs, **When** it is measured, **Then** the metric is
   unknown with the reason.

---

### User Story 2 - Find the metric and its source in the catalog (Priority: P1)

**Why this priority**: AC-1.

**Acceptance Scenarios**:

1. **Given** the registry, **When** the catalog golden is generated, **Then** it lists `rhythm.measured_swing_ratio`
   with the eighth-pair rule, the ratio and a source naming Nelias et al. 2022 and its DOI (AC-1 pass); the golden
   check fails when the entry is missing.
2. **Given** `metrics.catalog`, **When** it lists every metric, **Then** the id appears once.

### Edge Cases

- An eighth pair is a beat with an onset at the beat start, exactly one onset inside the beat between 40% and 80% of
  the beat, and an onset at the next beat start (each beat position within one twelfth of a beat); beats with other
  onset patterns (sixteenths, triplets of three, rests) are skipped.
- Each track is measured on its own sorted, distinct onsets (drums included); pairs from all tracks are pooled.
- The ratio uses inter-onset times (long = second onset minus first, short = next beat onset minus second), as the
  published measure; note release times are ignored.
- The median of the pair ratios is reported, so a few odd pairs do not move it.
- The metadata `analysis.swing` is never read.
- Beat length is the first meter's beat.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The registry MUST include `rhythm.measured_swing_ratio` in family `literature`, category Rhythm, kind
  descriptor, version 1.
- **FR-002**: For every track, the sorted distinct onsets of notes with positive duration MUST be scanned for eighth
  pairs: an onset o0 within one twelfth of a beat of a beat tick B, the next onset o1 with 0.4 beat <= o1 - B <= 0.8
  beat, and the onset after it o2 within one twelfth of a beat of B + 1 beat (so o1 is the only onset between o0 and
  o2); each pair gives ratio = long / short with long = o1 - o0 and short = o2 - o1.
- **FR-003**: raw = median of all pair ratios (pooled over tracks; even count: mean of the two middle values);
  normalized = clamp((raw - 1) / 2, 0, 1) (1:1 maps to 0, 3:1 to 1); confidence = min(1, pairs / 32).
- **FR-004**: Unknown, with reason, when fewer than four eighth pairs are found.
- **FR-005**: The explanation MUST state the pair count, the median and the number of tracks contributing.
- **FR-006**: The value MUST come from note timing only; the declared swing metadata MUST NOT be read.
- **FR-007**: Registry entry with formula, units ("long:short eighth ratio"), direction (more uneven eighth pairs;
  not "better"), advisory range 0.0-0.5 of the normalized value, scope, confidence, unknown conditions, overlap
  (`shared-input: groove.timing_deviation, expression.microtiming`), fixture and a source naming Nelias et al. 2022
  doi:10.1038/s42005-022-00995-z.
- **FR-008**: All metric surfaces pick it up from the registry; validity card and relation declarations exist;
  existing metric values unchanged; Qt-free core, offline.

### Key Entities

- **Eighth pair**: (track, beat, long ticks, short ticks, ratio).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A song swung at 0.66 and exported then read back measures within 0.1 of 2.0.
- **SC-002**: A straight song with swing metadata 0.66 measures exactly 1.0.
- **SC-003**: The catalog golden lists the metric with definition and publication; removal fails the check.
- **SC-004**: Existing metric values are unchanged on the reference fixtures.

## Assumptions

- The swing feature used by the planted fixture is the product's eighth-pair swing (MG-1063 swing primitive), the same
  rule song generation uses; the export path is the standard MIDI writer and reader.
- Tolerance 0.1 absorbs the tick rounding of the swing (317/163 = 1.945).
- Shared group decisions as in MG-1248.
