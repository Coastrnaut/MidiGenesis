# Feature Specification: Melodic anchoring index metric

**Feature Branch**: `feat/mg-1248-1252-metrics` (group of MG-1248..MG-1252; spec folder
`specs/1249-mg-1249-melodic-anchoring-index-metric`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1249 (backlog group PG-25, source keys G-02 and CX015-0218; nearest none). Scope: evaluate_metrics
reports the melodic anchoring index (share of structural melody notes on chord tones). Acceptance: AC-1
metrics_catalog lists the metric with its definition and the literature source [pass: catalog golden / fail: metric
missing]; AC-2 evaluate_metrics gives the expected value on a planted fixture [pass: planted melody with known
structural notes / fail: all-note ratio]. Literature: melodic anchoring index (MAI) of "The MPB Corpus: A Dataset of
Melody, Rhythm, Harmony, and Melody-Harmony Relationships in Brazilian Popular Music", TISMIR 2026,
doi:10.5334/tismir.357, Sec 3.3 (pp. 572-573) and Table 6 (recorded in
`docs/lab/engineering/rounds/round6/style-bands-sources.json`: no registry metric computes it).

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions), recorded as a lead-reviewable decision.

- Q: How is a melody note judged structural when the score has no hand annotation? → A: By a fixed rule: on a beat of the first meter, or at least one beat long; short off-beat notes are inflections and are skipped; FR-003.
- Q: Which pitch classes anchor a structural note? → A: Only the chord event's own pitch classes (root, third, fifth and any written seventh); tensions do not anchor, matching the paper's split of chord tones from tensions; FR-004.
- Q: Should inflections be reported? → A: Yes, as a count in the explanation only (not a second metric); FR-007.
- Q: Which advisory range is documented? → A: 0.55-0.8, the published per-composer range 0.582-0.741 rounded outward; advisory only; FR-008.

## User Scenarios & Testing *(mandatory)*

The users are a person or an AI agent reading a song's metric vector through `evaluate.metrics`, and a researcher
comparing MidiGenesis melodies with the published per-composer MAI values (0.582-0.741).

### User Story 1 - Read how strongly the melody's structural notes anchor to the harmony (Priority: P1)

A person wants to know what share of the melody's structural notes (the notes that carry the line, not passing
inflections) sit on tones of the supporting chord, as the published index does, so ornamental passing notes do not
pull the number down.

**Why this priority**: it is the feature (AC-2); existing chord-tone metrics count every note or every on-beat note of
every track.

**Independent Test**: a planted melody over one C major chord with four structural notes (three on chord tones, one
on a non-chord tone) and four short off-beat non-chord inflections, measured through `evaluate.metrics`.

**Acceptance Scenarios**:

1. **Given** the planted melody, **When** `evaluate.metrics` measures it, **Then** the metric is known with value
   0.75 (3 of 4 structural notes on chord tones) (AC-2 pass).
2. **Given** the same melody, **When** the share of all melody notes on chord tones is computed, **Then** it is 0.375,
   and the metric value is not equal to it (AC-2 planted failure: an all-note ratio would fail scenario 1).
3. **Given** a song with no chord map, an empty melody line, or no structural melody note inside a chord span,
   **When** it is measured, **Then** the metric is unknown with the reason.

---

### User Story 2 - Find the metric and its source in the catalog (Priority: P1)

**Why this priority**: AC-1.

**Independent Test**: the committed catalog golden lists the id with formula and source; `metrics.catalog` lists it.

**Acceptance Scenarios**:

1. **Given** the registry, **When** the catalog golden is generated, **Then** it holds the metric id, the structural
   note rule, the formula and a source naming the MPB Corpus paper and its DOI (AC-1 pass); the golden check fails
   when the entry is missing (AC-1 planted failure).
2. **Given** `metrics.catalog`, **When** it lists every metric, **Then** the id appears once.

### Edge Cases

- The published corpus is annotated by hand; here a note is structural by a fixed, documented rule (FR-003). The
  catalog states that this is a rule-based approximation of the hand annotation.
- A note on a beat is structural even when short; a long note (at least one beat) is structural even when off the
  beat; only short off-beat notes are inflections.
- Chord tones are the chord event's own pitch classes (triad or seventh chord as written in the chord map); tensions
  (any other pitch class, declared or not) do not anchor.
- Overlapping chord events: last covering chord event wins; half-open spans; zero-duration notes ignored.
- Transposing notes and chords together leaves the value unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The registry MUST include `harmony.melodic_anchoring_index` in family `literature`, category Harmony,
  kind descriptor, version 1.
- **FR-002**: The melody line MUST be the MG-617 whole-song melody line.
- **FR-003**: A melody note with positive duration MUST be structural when its onset is on a beat (onset tick is a
  multiple of the beat length of the first meter) or its duration is at least one beat; every other melody note is
  an inflection and is not counted.
- **FR-004**: A structural note MUST be counted only when a chord sounds at its onset (half-open span, last covering
  chord wins); it is anchored when its pitch class is one of the chord's pitch classes.
- **FR-005**: raw = normalized = anchored structural notes / counted structural notes; confidence = min(1, counted /
  32).
- **FR-006**: Unknown, with reason, when there is no chord map, the melody line is empty, or no structural note starts
  inside a chord span.
- **FR-007**: The explanation MUST state the counts and the number of inflections skipped.
- **FR-008**: The registry entry MUST carry formula, units, direction, advisory range 0.55-0.8 (the published
  per-composer range rounded outward), scope, confidence rule, unknown conditions, overlap
  (`shared-input: harmony.melody_onset_chord_tone_ratio, harmony.chord_tone_ratio`), fixture, and a source naming the
  MPB Corpus paper (TISMIR 2026, doi:10.5334/tismir.357, Sec 3.3) and stating the rule-based structural-note
  approximation.
- **FR-009**: All metric surfaces MUST pick the metric up from the registry; it MUST have a validity card and relation
  declarations; existing metric values and order MUST be unchanged; Qt-free core, offline.

### Key Entities

- **Structural note / inflection**: melody notes kept or skipped by the FR-003 rule.
- **Chord map, melody line, metric spec/value**: as in MG-1248.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted fixture the value is exactly 0.75 while the all-note ratio of the same melody is 0.375.
- **SC-002**: The catalog golden lists the metric with definition and publication (title, year, DOI); removal fails
  the golden check.
- **SC-003**: Existing registered metrics keep their values on the existing reference fixtures.
- **SC-004**: Each of the three unknown cases reports unknown with a reason.

## Assumptions

- Rule-based structural notes (on-beat or at least one beat long) approximate the paper's hand annotation of
  structural notes versus inflections; the paper reports inflections at about one fifth of melody notes.
- The first meter's beat is used for the on-beat test, as in `harmony.accented_nct_resolution`.
- Shared group decisions (family `literature`, regenerated metric docs, relation-table hash recorded for the lead) are
  as in MG-1248.
