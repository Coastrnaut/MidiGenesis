# Feature Specification: Onset-count melody chord-tone ratio metric

**Feature Branch**: `feat/mg-1248-1252-metrics` (group of MG-1248..MG-1252; spec folder
`specs/1248-mg-1248-onset-count-melody-chord-tone-ratio-metric`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1248 (backlog group PG-24, source keys G-01 and CX015-0218; nearest MG-260). Scope: evaluate_metrics
reports the onset-count melody chord-tone ratio (all melody notes, chord sounding at the onset). Acceptance: AC-1
metrics_catalog lists the metric with its definition and the literature source [pass: catalog golden / fail: metric
missing]; AC-2 evaluate_metrics gives the expected value on a planted fixture [pass: melody with 3 of 4 onsets on chord
tones -> 0.75 / fail: duration-weighted value]. Literature: chord tone ratio of Choi et al. 2021, "Chord Conditioned
Melody Generation With Transformer Based Decoders", IEEE Access, doi:10.1109/access.2021.3065831, Sec V-A-2 and
Table 2 (recorded in `docs/lab/engineering/rounds/round6/style-bands-sources.json`, which states that no existing
registry metric matches this definition).

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions), recorded as a lead-reviewable decision.

- Q: Which notes form "the melody" counted by the metric? → A: The project's whole-song melody line (MG-617 rule), so the metric agrees with the other melody metrics; FR-002.
- Q: Do melody notes that start where no chord sounds count in the denominator? → A: No, they are left out (the published ratio is defined against the chord at the onset); FR-003.
- Q: Should intervals declared as intentional tensions (metadata `analysis.tensions`) count as chord tones? → A: No; the metric follows the published chord-membership definition, and `harmony.chord_tone_duration` keeps the tension-aware view; FR-004.
- Q: Should the metric be a conformance metric (higher = conventional preference) or a descriptor? → A: Descriptor: published work compares it with real corpora rather than maximising it; FR-001.

## User Scenarios & Testing *(mandatory)*

The users are a person or an AI agent reading the metric vector of a song through `evaluate.metrics` (MCP) or the
analysis surfaces, and a researcher comparing MidiGenesis output with the published chord tone ratio.

### User Story 1 - Read the published chord tone ratio of a melody (Priority: P1)

A person asks for the metrics of a song and wants the share of melody notes whose pitch belongs to the chord sounding
when the note starts, counted note by note as in the published definition, so the number can be compared with
published values.

**Why this priority**: it is the feature itself (AC-2); the existing metrics count on-beat notes of every track or
weight notes by duration, so none gives this value.

**Independent Test**: a planted song with one chord and a four-note melody (three chord tones, one non-chord tone,
note lengths chosen so the duration-weighted share is not 0.75) is measured through `evaluate.metrics`.

**Acceptance Scenarios**:

1. **Given** a song whose melody has four notes inside one C major chord, three of them on C, E or G and one on D,
   where the D lasts longer than the three chord tones together, **When** `evaluate.metrics` measures it, **Then**
   the metric is known with value 0.75 (AC-2 pass).
2. **Given** the same song, **When** the duration-weighted share of chord-tone time is computed for the same melody
   notes, **Then** it differs from 0.75 by more than 0.1, and the metric value is not equal to it (AC-2 planted
   failure: a duration-weighted implementation would fail scenario 1).
3. **Given** a song with no chord map, or whose melody notes all start outside every chord span, **When** it is
   measured, **Then** the metric is unknown with a reason naming the cause.

---

### User Story 2 - Find the metric and its source in the catalog (Priority: P1)

A person or agent lists the metric catalog and finds the metric with its exact definition and the published source,
so they know what the number means and where it comes from.

**Why this priority**: AC-1; a metric without a definition and source cannot be interpreted.

**Independent Test**: the committed metric catalog golden (the generated registry JSON and markdown) lists the id with
its formula and a source naming the publication; `metrics.catalog` returns the id.

**Acceptance Scenarios**:

1. **Given** the registry, **When** the catalog golden is generated, **Then** it contains the metric id, its formula,
   units, scope, unknown conditions and a source naming Choi et al. 2021 and its DOI (AC-1 pass), and the golden check
   fails when the committed golden lacks the metric (AC-1 planted failure: metric missing).
2. **Given** the MCP `metrics.catalog` tool, **When** it lists every metric, **Then** the id appears once.

### Edge Cases

- Overlapping chord events at a note onset: the chord sounding at the onset is the last chord event in chord-map order
  that covers the onset (the rule the voice family already uses).
- A melody note that starts exactly at a chord's end belongs to the next chord (spans are half-open: start <= t < end).
- Declared intentional tensions (metadata `analysis.tensions`) are not counted as chord tones: the published
  definition uses chord membership only. The existing `harmony.chord_tone_duration` keeps honouring them.
- Notes with zero duration are ignored; drum and percussion tracks never form the melody line.
- A song with chords but an empty melody line is unknown ("no melody line").
- Transposing the whole song (notes and chords) leaves the value unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The metric registry MUST include the metric `harmony.melody_onset_chord_tone_ratio` in a new metric
  family `literature` (metrics re-implemented from a published definition), category Harmony, kind descriptor,
  version 1.
- **FR-002**: The melody line MUST be the project's whole-song melody line (MG-617 rule: all Lead-role tracks merged,
  else the non-bass theme tracks, else the highest pitched track; top note per onset).
- **FR-003**: For every melody-line note with positive duration, the metric MUST find the chord sounding at the note's
  onset (half-open chord span; last covering chord event wins). Notes with no chord at their onset are not counted.
- **FR-004**: A counted note MUST be a chord tone when its pitch class equals the pitch class of one of the chord's
  pitch classes; declared tensions are not chord tones for this metric.
- **FR-005**: The raw and normalized value MUST be (chord-tone notes) / (counted notes), each note counting once
  regardless of its duration; confidence = min(1, counted notes / 32).
- **FR-006**: The metric MUST be unknown, with the reason in the explanation, when the song has no chord map, the
  melody line is empty, or no melody note starts inside a chord span.
- **FR-007**: The explanation of a known value MUST state the counts ("N of M melody onsets on chord tones").
- **FR-008**: The registry entry MUST carry the formula, units, direction (what a higher value means, never
  "better"), advisory target range 0.5-0.9, scope, confidence rule, unknown conditions, overlap
  (`shared-input: harmony.chord_tone_ratio, harmony.chord_tone_duration`), fixture and a source naming Choi et al.
  2021 and doi:10.1109/access.2021.3065831 Sec V-A-2.
- **FR-009**: `evaluate.metrics`, `metrics.catalog`, the registry JSON and markdown exports and every surface that
  lists registered metrics MUST include the metric through the registry (no surface-specific list).
- **FR-010**: The metric MUST have a validity card (status unchecked, interpretation "diagnostic, not quality") and
  a relation declaration for every declared relation, like every registered metric.
- **FR-011**: Existing metric values, ids and order MUST be unchanged; the new family is appended after the existing
  families.
- **FR-012**: The computation MUST live in the Qt-free core and use no network or provider.

### Key Entities

- **Melody line**: the whole-song melody notes (MG-617 rule), onset order.
- **Chord map**: the song's chord events (start, duration, root, pitch classes).
- **Metric spec / value**: the registry entry (definition, source) and the measured value (raw, normalized,
  confidence, unknown, explanation).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted fixture the reported value is exactly 0.75 (3 of 4 onsets) and the duration-weighted
  share of the same notes differs from it by more than 0.1.
- **SC-002**: The committed catalog golden lists the metric with its definition and the publication (author, year,
  DOI), and the golden check fails if the entry is removed.
- **SC-003**: 100% of registered metrics keep their previous values on the existing reference fixtures (baseline
  snapshot and family tests unchanged).
- **SC-004**: The three unknown cases (no chord map, empty melody, no onset inside a chord) each report unknown with
  a reason.

## Assumptions

- The published definition counts melody notes whose pitch belongs to the chord at the onset; the paper's melody is a
  single line, which corresponds to the MG-617 melody line here.
- A new family `literature` groups the five metrics of MG-1248..MG-1252 (one subsystem); its per-metric source field
  names each publication.
- Advisory range 0.5-0.9 is a genre-neutral documentation default, not a quality target.
- Regenerating the committed metric docs (registry JSON, catalog markdown, cards, relation and validity tables) is part
  of this feature; the test catalogs and `tests/test-audit.tsv` are regenerated by the lead.
- The relation-declaration table hash changes when rows are added; the old and new hashes are recorded in the
  feature's evidence for the lead's E41 deviation note (MG-1058 precedent).
