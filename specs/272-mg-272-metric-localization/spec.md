# Feature Specification: MG-272 Metric localization

**Feature Branch**: `worktree-agent-ae7e36af59a69472a` (spec directory `272-mg-272-metric-localization`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-272 Metric localization: Return bar/track/phrase slices, supporting note IDs, confidence and diagnostic suggestions. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Localized fixture identifies planted defect without global mutation. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (read-only, offline, Qt-free, reuses the registry computation).

- Q: How exactly is a slice built? → A: A copy of the composition in which only the slice's notes are kept (every other field, including tracks emptied of notes, sections, chords, key, key changes, tempo and meter maps and metadata, is unchanged). Bar slices: one per bar from bar 0 to the bar of the last onset (meter map), notes whose start lies in the bar. Track slices: one per track with at least one note, that track's notes only. Phrase slices: one per melody phrase (MG-266 rule), notes of all tracks starting in [first phrase onset, end of the phrase's last note).
- Q: Which value is localized and what is the song-level value? → A: The metric's normalized value (0..1) recomputed on each slice with the unchanged registry computation (baseline from the round-1 computation, round-2 families from the extended computation without the audio family); the song-level value is the registry value for the whole piece. Raw value, unknown flag, confidence and explanation are carried per slice.
- Q: Which slices are flagged and in what order? → A: Per slice kind, typical value = median of the known slice values (at least 2 known slices required, else nothing of that kind is flagged); deviation = value - typical; a known slice is flagged when |deviation| >= threshold (default 0.15 on the normalized scale). Flagged slices are ranked by |deviation| descending, ties by kind (bar, track, phrase) then index.
- Q: What confidence and suggestion does a flagged slice carry? → A: Confidence = slice metric confidence x min(1, |deviation| / (2 x threshold)). Suggestion: "<kind> <label> (bars a-b[, track t]): <metric id> = <value> vs typical <median> (higher means: <direction>); review notes <ids>. Advisory only; nothing was changed." Supporting note ids = every note in the slice, track order then onset order.
- Q: Which errors exist? → A: Unregistered id -> `localization.unknown_metric`; audio family -> `localization.unsupported_family`; threshold <= 0 or no slice kind selected -> `localization.bad_options`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Where does a metric value come from? (Priority: P1)

A producer sees a song-level metric value (for example a high dissonance rate) and wants to know where in the
piece it comes from: which bars, which tracks and which melodic phrases carry it, with the identities of the
notes in each slice, a confidence, and a short diagnostic suggestion pointing at the outlying region.

**Why this priority**: A single song-level number cannot be acted on; editing and critique need a location.
Every registered metric already describes the whole piece; localization recomputes the same metric on parts of
it without changing any definition.

**Independent Test**: an otherwise consonant 8-bar piece with a dissonant cluster planted in bar 5. The bar
slices of the dissonance rate show bar 5 as the outlier, the top-ranked flagged slice is bar 5, its supporting
note identities include every planted note, and the composition and all song-level metric values are
unchanged afterwards.

**Acceptance Scenarios**:

1. **Given** the planted piece and the dissonance-rate metric, **When** localized by bar, **Then** bar 5 is the first flagged slice and its note identities include all planted notes.
2. **Given** the same piece localized by track, **Then** the track carrying the cluster is flagged.
3. **Given** any localization, **Then** the composition is unchanged and the song-level value equals the value the registry computes for the whole piece.

---

### User Story 2 - Diagnostic suggestions and confidence (Priority: P1)

A reviewer wants each flagged slice explained in one sentence: which slice, its value against the typical
slice value, what a higher value means for this metric, and which notes to look at. Suggestions are advisory
and never applied automatically.

**Acceptance Scenarios**:

1. **Given** a flagged slice, **Then** its suggestion names the slice, the metric, the slice and typical values, the metric's direction text and the note identities, and states that nothing was changed.
2. **Given** slices with too little material, **Then** they are unknown with a reason and never flagged.
3. **Given** a piece where every slice is alike, **Then** no slice is flagged and no suggestion is produced.

---

### User Story 3 - Error paths (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an unregistered metric id, **Then** localization is refused with an explicit error.
2. **Given** an audio preview descriptor, **Then** localization is refused with an explicit error (render-level descriptors are not localized by slicing notes).
3. **Given** an empty composition, **Then** there are no slices and the song-level value is reported as the registry reports it (unknown).

### Edge Cases

- Bar slices hold the notes starting in the bar; track slices hold one track's notes; phrase slices hold the notes of all tracks starting within a melody phrase (MG-266 phrase rule).
- Everything else of the piece (sections, chords, key, tempo and meter maps, other tracks without notes) is kept in each slice so metric definitions stay unchanged.
- Slices whose metric is unknown are listed with the reason and excluded from the typical value and flagging.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Localize any registered symbolic metric (baseline or round-2) over bar, track and phrase slices, each slice reporting kind, index, label, bar and tick range, track, value, raw value, unknown flag, confidence, deviation from the typical slice value and supporting note identities.
- **FR-002**: Flag outlying slices by a documented rule, ranked by deviation, each with a confidence and a diagnostic suggestion; suggestions are advisory text only.
- **FR-003**: The input composition is never modified, and the reported song-level value equals the registry's value for the whole piece.
- **FR-004**: Refuse unregistered metric ids and audio descriptors with explicit errors.
- **FR-005**: An independent oracle recomputes bar and track slice values for oracle-covered metrics on reference fixtures with 0 mismatches.
- **FR-007**: Slice construction, values, flagging, confidence, suggestion text and error codes per Clarifications.
- **FR-006**: Metric definitions, the 39 baseline values, the registry and the composite are unchanged.

### Key Entities

- **Slice**: a kind (bar, track, phrase), an index, a region and the notes it holds.
- **Localization**: song-level value, slices, flagged slices in rank order and suggestions.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted defect is the top-ranked flagged bar slice and its notes include 100% of the planted notes.
- **SC-002**: Composition serialization and all song-level registry values are byte-identical before and after localization.
- **SC-003**: Oracle 0 mismatches; baseline 0 differences; registry count unchanged.

## Assumptions

- Slicing is restriction to a subset of notes; slice values are therefore the same metric on less material and carry lower confidence.
- Non-goals: no automatic repair, no new metric, no change to metric formulas, no audio localization, no quality judgement.
- Read-only analysis; locks unaffected; offline; Qt-free; no new dependency.
