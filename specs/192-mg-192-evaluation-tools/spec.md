# Feature Specification: MG-192 Evaluation tools

**Feature Branch**: `worktree-agent-aff244ded4e2b1d4b` (spec directory `192-mg-192-evaluation-tools`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-192 Evaluation tools: Expose hard gate, metric vector, localized diagnoses, comparison and uncertainty. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No aesthetic certainty claim; reject invalid score. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What are the tools, classes and capabilities? → A: All read-only with `score.read` over an opened project or candidate:
  `evaluate.gate`, `evaluate.metrics`, `evaluate.diagnose`, `evaluate.compare`, `evaluate.uncertainty`.
- Q: What makes a score "invalid" and how is it rejected? → A: A score is invalid when structural validation of the composition
  reports at least one error (e.g. pitch or velocity outside MIDI range, non-positive duration, broken time map). `evaluate.gate`
  always reports (it is the place to see why); every measuring tool (`metrics`, `diagnose`, `compare`, `uncertainty`) first validates
  and refuses with `mcp.evaluate.invalid_score` (first diagnostics in the message, no figures). Style, range and role checks are gate
  options, not validity: they never block measurement. Client-supplied numbers are validated too: schema bounds, and objectives with
  `low > high` or unknown metric ids are refused (`mcp.evaluate.bad_objective`, `ranking.unknown_metric`).
- Q: How is "no aesthetic certainty claim" made checkable? → A: Every measuring result carries `assessment` {`aesthetic_judgement`:
  false, `statement`: fixed text "Metric values are estimates of measurable properties with stated confidence; they are not
  judgements of musical quality."}; unknown metrics omit `value` (never 0); tests scan all evaluation tool descriptions and result
  texts for the banned words good, better, best, pleasing, beautiful, excellent, "high quality" (case-insensitive, whole words).
- Q: Which metrics and which interpretation? → A: The symbolic registered metrics (all families except the render-level audio
  descriptors), registry order, paged (`limit` 1..200, default 50), filter by `family` or `ids` (1..64). Optional `style`: fit via the
  MG-273 calibrated band when the style is calibrated (built-in synthetic reference set, computed once per server process), else the
  MG-261 advisory table; reported as `fit` below|within|above|unknown with `fit_source` calibrated|advisory.
- Q: What do comparison and uncertainty take? → A: `evaluate.compare`: `candidate_a` (absent = the project) and `candidate_b`
  (required), optional `ids`, optional `objectives` 1..16 {`metric`, `sense` more|less|target, `low`, `high`, `weight` 0..100};
  rows per MG-276 differences; relation from the MG-274 dominance rule with the incomparable unknown policy.
  `evaluate.uncertainty`: `perturbation` transpose|tempo|velocity|thin, `steps` 1..6 (default 3), optional `ids`; rows per the MG-273
  sweep plus `confidence` summary {known, unknown, mean_confidence, min_confidence}.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Check validity and measure a piece honestly (Priority: P1)

Claude asks whether an opened project or candidate passes the hard validation gate (structure, required roles, length, playable
ranges, untouched locks) and then asks for its metric vector. Every metric comes with its value, units, confidence, whether it is
unknown, an explanation and how to read it (what a higher value means, an advisory range); unknown values are never shown as
zero. Results state that metrics are estimates of measurable properties and never a judgement of musical quality, and a piece
whose score is structurally invalid is refused instead of measured.

**Why this priority**: "No aesthetic certainty claim; reject invalid score" is the acceptance.

**Independent Test**: Gate and measure a valid fixture (values equal to the library's computation, unknowns flagged, no value for
unknown metrics, no quality wording anywhere); corrupt the score (a note outside MIDI range, a zero-length note) and check that
every measuring tool refuses with a typed reason while the gate reports the errors.

**Acceptance Scenarios**:

1. **Given** a valid piece, **When** the gate runs, **Then** it reports pass/fail and every diagnostic with severity and location.
2. **Given** a valid piece, **When** metrics are requested, **Then** each value equals the library's computation, unknown metrics
   carry no value, and the result states no aesthetic judgement.
3. **Given** a structurally invalid score, **When** metrics, diagnoses, comparison or uncertainty are requested, **Then** the
   request is refused with a typed reason and no figures are returned.
4. **Given** any evaluation result or description, **Then** it contains no claim that the music is good, better, best, pleasing or
   of high quality.

---

### User Story 2 - Find where a property deviates (Priority: P1)

Claude asks where in the piece a metric deviates from its typical value: by bar, by part and by phrase, with the notes involved, a
confidence and an advisory suggestion that is never applied.

**Independent Test**: Localize a metric on a fixture; the flagged slices, deviations and note ids equal the library's output.

**Acceptance Scenarios**:

1. **Given** a metric id, **Then** flagged slices are ranked by deviation with note ids, confidence and an advisory suggestion.
2. **Given** an unknown metric or a render-level metric, **Then** a typed refusal.

---

### User Story 3 - Compare two versions and see how certain the figures are (Priority: P2)

Claude compares a project with a candidate (or two candidates) metric by metric, optionally against stated objectives (more, less
or a target band) to see whether one version dominates the other on those objectives only; and asks how sensitive metrics are to
small perturbations (transposition, tempo, velocity, thinning) to judge how much to trust them.

**Independent Test**: Compare project and candidate (differences equal the library's), with objectives (dominance relation equal to
the library's rule); refuse an objective with an inverted band or negative weight; run a sensitivity sweep and match the library.

**Acceptance Scenarios**:

1. **Given** two versions, **Then** per-metric values, deltas and unknowns are reported, sorted by size of difference.
2. **Given** objectives, **Then** the relation is one of a-dominates, b-dominates, equal or incomparable, stated as a relation on
   those objectives only.
3. **Given** an invalid objective (band low > high, weight < 0, unknown metric), **Then** a typed refusal.
4. **Given** a perturbation and steps, **Then** each metric is classified invariant, sensitive or unknown with its maximum change.

### Edge Cases

- Empty piece: metrics are unknown (never zero); gate reports what fails.
- Render-level (audio) metrics are not computed by these tools (symbolic metrics only), stated in results.
- A candidate is gated against its base project's locks.
- Large pieces: results paged and bounded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The server MUST run the hard gate on a project or candidate with optional required roles, exact length and range
  enforcement, checking a candidate's locked material against its project.
- **FR-002**: The server MUST return the metric vector (symbolic registered metrics) with value, raw value, units, confidence,
  unknown flag, explanation, direction text and advisory range, filterable by family or ids and paged; with an optional style, the
  interpretation (below/within/above/unknown) against the style or calibrated band.
- **FR-003**: The server MUST localize one metric to bar, part and phrase slices with flagged slices, note ids, confidence and
  advisory suggestions (never applied).
- **FR-004**: The server MUST compare two versions metric by metric and, with objectives, report the dominance relation.
- **FR-005**: The server MUST report metric sensitivity to a chosen perturbation and a confidence summary.
- **FR-006**: Measuring tools MUST refuse a structurally invalid score with a typed reason and return no figures.
- **FR-007**: Results and descriptions MUST NOT claim musical quality or aesthetic certainty; every measuring result carries an
  explicit statement that figures are estimates of measurable properties and a flag that no aesthetic judgement is made.
- **FR-008**: Evaluation tools are read-only (no session change), deterministic, bounded, with no shell, file, network or process
  capability.

### Key Entities

- **Gate report**: passed, diagnostics (severity, code, message, part, note, tick), counts.
- **Metric value**: id, family, kind, value?, raw, units, confidence, unknown, explanation, direction, advisory range, fit.
- **Localization**: metric, global value, typical values, flagged slices (kind, label, bars, part, value, deviation, confidence,
  suggestion, note ids).
- **Comparison**: rows (metric, a, b, delta), objectives, relation.
- **Sensitivity**: perturbation, steps, rows (metric, values per step, maximum change, classification).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of reported metric values equal the library's computation; 100% of unknown metrics carry no value.
- **SC-002**: 100% of measuring requests on an invalid score are refused; the gate reports every injected error.
- **SC-003**: 0 occurrences of quality wording (good, better, best, pleasing, beautiful, excellent, high quality) across all
  evaluation tool descriptions and results on the fixtures; 100% of measuring results carry the no-judgement flag.
- **SC-004**: Comparison, dominance, localization and sensitivity outputs equal the library's; existing tests stay green in Debug,
  Release and core-only builds.

## Non-goals

- No new metrics, no audio rendering, no weighting into a single "quality score", no ranking of populations (MG-193), no changes to
  projects or candidates.

## Assumptions

- MG-183..MG-191 exist; the hard gate, metric registry, calibration (MG-273), localization (MG-272), candidate differences (MG-276)
  and the ranking dominance rule (MG-274) are reused unchanged.
