# Feature Specification: MG-276 Evaluation visualization

**Feature Branch**: `worktree-agent-ace89066549200fa2` (spec directory `276-mg-276-evaluation-visualization`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-276 Evaluation visualization: Add self-similarity heatmap, tension/energy curves, per-track metric breakdown and candidate differences. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Qt model and rendered plot tests; export JSON/CSV. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (local, offline, read-only analysis; exports are user-chosen local files).

- Q: How are bars, tension and energy defined? → A: Bars 0..B-1 where B = max(bar of the last note end, size of the MG-266 self-similarity matrix). Tension = MG-262 tonal tension proxy of the bar (unknown when the bar has no sounding pitched material). Energy = (onsets in the bar per quarter note) x (mean onset velocity / 127), divided by the maximum over bars (0 for bars without onsets; all 0 when the piece is empty).
- Q: Which metrics are broken down per track and how? → A: Default list: pitch.range_semitones, pitch.class_entropy_weighted, interval.mean_abs, rhythm.onset_entropy, rhythm.syncopation, texture.polyphony_mean, expressive.dynamic_range, harmony.dissonance_rate; each computed with the unchanged registry computation on a copy of the piece holding only that track's notes; tracks without notes are omitted. Errors: `evaluation.unknown_metric`, `evaluation.unsupported_family` (audio).
- Q: How are candidate differences ordered? → A: Union of metric ids (A's order, then B's extra ids); difference = B - A on the normalized scale when both are known; ordered by absolute difference descending, then id; rows with an unknown side last (no difference shown).
- Q: What are the export layouts? → A: JSON: schema `mg.evaluation_view.v1` with `bars`, `self_similarity` (matrix), `tension`/`energy` ([{bar, value|null}]), `breakdown_metrics`, `tracks` ([{track, name, role, notes, metrics:[{id, value|null, unknown, confidence}]}]) and `candidates` ({a, b, differences:[{metric, a, b, delta}]}). CSV: header `kind,row,column,value`; rows `similarity,i,j,v`, `tension,bar,,v`, `energy,bar,,v`, `track_metric,<track>,<metric>,v`, `difference,<metric>,a|b|delta,v`; empty value = unknown; RFC 4180 quoting; written atomically.
- Q: How are the Qt models and rendered plot demonstrated? → A: Offscreen tests: model row/column counts, display/user/background/tooltip roles and headers against the core view; the plot is rendered to an image and pixels at heatmap cell centres must equal the cell colour of their value, and pixels near computed curve points must carry the tension and energy colours; the studio dock exists, its buttons carry accessible names and its tables name their corner buttons; the panel recomputes when shown after document changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the form and the arc of a piece (Priority: P1)

A producer opens the evaluation view of the current composition and sees a bar-by-bar self-similarity heatmap
(repeated material shows as dark blocks) next to a tension curve and an energy curve over the bars, with the
same numbers available as tables.

**Why this priority**: Form and arc are the most requested evaluation views; numbers alone hide where repetition
and climaxes are.

**Independent Test**: a fixture with known repeated bars (including a transposed repeat) shows maximum similarity
for repeated bar pairs in both the table and the rendered heatmap, and the loudest, densest bars hold the energy
maximum in the curve table and in the rendered plot.

**Acceptance Scenarios**:

1. **Given** a piece with repeated bars, **When** the view is shown, **Then** the heatmap cells of repeated bar pairs show maximum similarity in the table and in the rendered image.
2. **Given** the piece, **Then** the curve table lists tension and energy per bar (unknown where a bar has no material) and the rendered plot draws both curves.
3. **Given** an empty composition, **Then** the view is empty without errors.

---

### User Story 2 - Per-track breakdown (Priority: P1)

A producer wants to see selected metrics computed for each track on its own, to find which part drives a value.

**Acceptance Scenarios**:

1. **Given** a piece with several tracks, **Then** a table lists each track with notes and its value for each selected metric (or "unknown").
2. **Given** an unregistered or audio metric selected for the breakdown, **Then** the request is refused with an explicit error.

---

### User Story 3 - Candidate differences (Priority: P1)

A producer comparing two candidates wants a metric-by-metric difference table, largest differences first, with
unknown values shown as such and never as zero.

**Acceptance Scenarios**:

1. **Given** two candidates, **Then** the differences table lists every metric with both values and the difference, largest absolute difference first, unknowns last.

---

### User Story 4 - Export (Priority: P2)

A reviewer wants the same data exported as JSON and as CSV for external analysis.

**Acceptance Scenarios**:

1. **Given** a computed view and a candidate comparison, **When** exported, **Then** the JSON contains the heatmap, curves, breakdown and differences, and the CSV contains one row per value in a stable long format.
2. **Given** an unwritable location, **Then** export fails with an explicit message and nothing partial is left.

### Edge Cases

- Bars without material: tension unknown; energy 0.
- Pieces longer than the existing self-similarity cap use that cap.
- Every interactive control has an accessible name; tables name their corner button.
- The view recomputes only while visible; otherwise it is marked stale and recomputed when shown.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Compute (outside the user interface) the bar self-similarity matrix, a per-bar tension proxy, a per-bar energy proxy, a per-track breakdown of selected registered symbolic metrics and metric-by-metric candidate differences.
- **FR-002**: Present them in the studio as table models and a painted plot (heatmap and curves), in a dockable panel.
- **FR-003**: Export the computed data as JSON and CSV with a documented layout; failures are reported.
- **FR-004**: Refuse unregistered and audio metrics for the breakdown with explicit errors.
- **FR-005**: Every button and table in the panel has an accessible name.
- **FR-007**: Bar range, proxies, breakdown metrics, difference ordering, export layouts and test demonstrations exactly as in Clarifications.
- **FR-006**: Values are labelled as proxies of measurable properties, never quality judgements; existing metric values, the registry and existing studio behaviour are unchanged.

### Key Entities

- **Evaluation view**: bars, similarity matrix, tension and energy curves, breakdown metric list, per-track rows.
- **Candidate difference**: metric, value A, value B, difference.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Table values equal the computed values for 100% of cells tested; rendered heatmap cells have the colour of their value; both curves appear in the rendered image.
- **SC-002**: Exports parse (JSON) and contain exactly one row per value (CSV: bars x bars similarity rows, one tension and one energy row per bar, one row per track and metric, three rows per difference).
- **SC-003**: 0 buttons without an accessible name in the panel and the studio.
- **SC-004**: Existing studio, metric and baseline tests unchanged and passing.

## Assumptions

- Tension uses the existing tonal tension proxy; energy is a documented proxy (onset density times mean velocity, scaled to the busiest bar); neither is a perception claim.
- Non-goals: no audio waveform view, no editing from the panel, no quality score.
- Offline; no new dependency beyond the existing Qt modules.
