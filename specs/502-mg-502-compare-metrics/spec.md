# Feature Specification: MG-502 Compare metrics

**Feature Branch**: `502-mg-502-compare-metrics`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-502 Compare metrics: Show raw values, target ranges, unknowns and localized findings. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No universal quality score claim; actual comparison provenance. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-501 (conservative sequencing predecessor in the candidate comparison
phase MG-497..MG-511; built in parallel on disjoint files). Builds on stored candidates (MG-363), proposal detail (MG-455)
and the symbolic metric registry with at least 100 metrics (MG-257..MG-275). Today proposal detail shows the stored
baseline measures of one candidate against its base. This feature lets the person put two to eight stored candidates
(and optionally their base version) side by side and read, for every chosen symbolic metric, the measured raw value with
its units, the normalized value, the confidence, whether it is unknown and why, the advisory target range and where the
value lies against it, plus the bars, tracks and phrases where a measure departs most from the rest of that candidate.
Every comparison names exactly what was compared (stored versions, verified hashes, metric registry version, the style
used for target ranges) so it can be reproduced. The comparison is computed from the stored song versions; it writes
nothing and contacts no provider. The candidates and versions belong to the song workspace; the comparison is a derived
view owned by nobody and kept nowhere.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Is a comparison saved in the song workspace? → A: No. It is recomputed from the stored versions every time; its fingerprint makes a repeat verifiable. Storing comparisons can be added later without changing the result format.
- Q: How is uncertainty shown for a measured value? → A: With the registry's own per-value confidence (0..1), its unknown flag and explanation, and the metric's confidence rule; the lower confidence of the two compared values is shown next to every difference. No new statistical model is invented.
- Q: What is the reference column? → A: The base version of the first candidate when the person asks for it (default on); otherwise the first candidate. Differences are always "column minus reference".
- Q: Which style decides the target ranges? → A: A style the person chooses, else the reference version's metadata style, else none (the registry's genre-neutral advisory range); the source is named in the provenance.
- Q: What happens when one input cannot be read or verified? → A: The whole comparison is refused with the record and reason; no partial table is shown.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read measured differences side by side (Priority: P1)

The musician picks three bass candidates of the same task and opens Compare metrics. A table shows one column per
candidate (and the base version as reference) and one row per symbolic metric: raw value with units, normalized value,
confidence, the difference from the reference column, and a plain sentence of what a higher value means. No column is
called better, no row is summed into a score.

**Why this priority**: Acceptance - no universal quality score claim.

**Independent Test**: For a fixture of two stored candidates and their base, every row's raw and normalized values equal
an independent computation of the registry on the stored versions; the comparison has no aggregate score field and its
text contains none of "quality score", "best", "winner" or "overall".

### User Story 2 - See unknowns and target ranges honestly (Priority: P1)

Rows whose metric cannot be measured for a candidate (for example no chords) say "unknown" with the registry's reason,
never zero. Each known value shows its advisory target range (the song's style range when one exists, else the registry's
genre-neutral range) and whether it is below, within or above it, labelled as advisory.

**Why this priority**: Measured values with uncertainty; unknown never hidden.

**Independent Test**: A candidate without harmony gets unknown rows (no number) with explanations; target ranges and fits
equal the registry's interpretation for the fixture style and for no style.

### User Story 3 - Find where a measure changes (Priority: P2)

For the metrics the musician chooses (by default the ones that differ most from the reference), the comparison lists
localized findings per candidate: bar, track or phrase slices whose value departs from that candidate's typical value,
with the deviation, a confidence and advisory wording; nothing is changed.

**Why this priority**: Localized findings in scope.

**Independent Test**: Findings equal the registry's localization of the stored candidate version for the same metric.

### User Story 4 - Know exactly what was compared (Priority: P2)

The comparison names every column's stored candidate (record, task, role, provider profile, model label, mock flag,
version and its verified hash, base version), the metric registry version and size, the style used for target ranges and
where it came from, and a comparison fingerprint that is identical when the same inputs are compared again (also after
reopening the song). It also states whether the measures stored with each candidate agree with the recomputed ones.

**Why this priority**: Acceptance - actual comparison provenance.

**Independent Test**: Two comparisons of the same inputs (before and after reopen) have identical fingerprints and rows;
changing a candidate changes the fingerprint; a damaged candidate is refused instead of compared.

### Edge Cases

- Fewer than one candidate, more than eight, or the same candidate twice: refused with the reason.
- An unknown or damaged candidate record or version: refused, nothing partial shown.
- A metric id that is not a registered symbolic metric: refused.
- Candidates of different tasks or bases: allowed; each column names its own base and the provenance says the bases differ.
- An empty candidate version (no notes): every metric reports unknown where the registry says so.
- Read-only workspace: comparing works (it writes nothing).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to compare 1..8 distinct stored candidates, with the base version of the first candidate as the reference column (default) or else the first candidate.
- **FR-002**: For each chosen symbolic metric (default: every registered symbolic metric) and each column the comparison MUST show the raw value and units, the normalized value, the confidence and the registry's explanation, computed from the stored, hash-verified version.
- **FR-003**: Unknown values MUST be shown as unknown with their explanation and MUST NOT be shown or counted as zero.
- **FR-004**: Each row MUST show the metric's direction text ("what a higher value means") and, for each known value, the advisory target range with its source (style table or registry neutral range) and the fit (below, within, above).
- **FR-005**: Each column after the reference MUST show the difference from the reference column when both values are known (with the lower of the two confidences), and nothing when either is unknown.
- **FR-006**: The comparison MUST NOT contain any aggregate, overall or quality score, ranking or "best" label, and MUST state that values are measurements, not judgements of quality.
- **FR-007**: The comparison MUST list localized findings per candidate for the chosen metrics (default: up to three known metrics with the largest absolute difference from the reference), at most five slices per candidate and metric, labelled advisory.
- **FR-008**: The comparison MUST carry provenance: per column the record hash, task, role, provider profile, model label, mock flag, version id, verified version hash and base version; the metric schema version and registered metric count; the style and its source; whether the stored measures of each candidate agree with the recomputed ones; and a fingerprint (SHA-256 of the canonical comparison) that is identical for identical inputs.
- **FR-009**: Computing a comparison MUST be refused as a whole when any input cannot be read or verified, MUST write nothing to the song workspace and MUST NOT contact any provider.
- **FR-010**: A Compare metrics panel MUST show the table, filters (changed rows only, chosen metrics), findings and provenance, keyboard operable with spoken names.

### Non-functional Requirements

- **NFR-001**: The core part has no Qt and no network; the comparison is deterministic.
- **NFR-002**: A comparison of 8 candidates of a 20-bar song over every symbolic metric completes within the targeted test's time limit (measured, not claimed).

### Non-goals

- Ranking or recommending candidates (MG-506); listening tests; approval (MG-454/MG-507); storing comparisons.

### Key Entities

- **Comparison column**: one stored candidate (or the base version) with its provenance.
- **Metric row**: metric id, units, direction, values per column, differences, target fits.
- **Localized finding**: candidate, metric, slice (bar/track/phrase), deviation, confidence, advisory wording.
- **Comparison provenance**: inputs, metric registry version, style source, stored-measure agreement, fingerprint.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the fixture, 100% of known values equal an independent registry computation on the stored versions.
- **SC-002**: 0 aggregate score fields and 0 forbidden phrases in the comparison text.
- **SC-003**: 100% of unknown values are labelled unknown with an explanation (0 shown as numbers).
- **SC-004**: Repeating a comparison (also after reopen) gives an identical fingerprint in 100% of runs; a changed input changes it.
- **SC-005**: Comparing writes 0 events and 0 versions; every panel control is reachable by keyboard and has a spoken name.

## Assumptions

- "Base version" means the base of the first candidate; other columns state their own base.
- The style for target ranges is the song version's metadata style when present, else none (registry neutral range).
- The localization and interpretation functions of the metric registry are reused unchanged; their tests remain the regression proof.
- The panel is standalone (undocked) like the other composer review panels until the shell hosts it.
