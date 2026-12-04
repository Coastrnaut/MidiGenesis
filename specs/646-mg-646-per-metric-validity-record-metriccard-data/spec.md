# Feature Specification: Per-metric validity record (MetricCard data) (MG-646, R6-006)

**Feature Branch**: `feat/mg-646-metric-card`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-646 (R6-006) Per-metric validity record (MetricCard data). Why: theme T2 (Research
instruments in CLI and MCP); informs paper reason C13-R1 (inventory.md; moves no claim reason). Who: people and agents
using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: the product states per metric what has and
has not been validated (C13-R1). Acceptance: 100% of registered metrics have a card; cards say `unchecked` where no
check exists (no invented status); the generated docs/lab/engineering/rounds/round6/metric-validity.md equals the
registry content. Failure that must be detectable: any metric lacks a record or claims checked status without a cited
check."

## Clarifications

### Session 2026-12-04

- Q: Who fills the records? → A: The feature agent, only from status already stated in docs/lab/paper (X6 for the 5
  checked metrics) and the registry itself; anything else is `unchecked`. No new literature search.
- Q: Where does the card live? → A: With the metric registry in the Qt-free core, next to each metric's existing
  description; the metric catalog completeness check reads it, and the registry export carries it; the MG-287 metric
  validity harness is not touched.
- Q: Which surfaces show the card in this feature? → A: None; R6-199 shows the card in the studio CLI, the MCP metrics
  catalog and the GUI tooltip.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every registered metric states its validity status (Priority: P1)

A person or agent reading a metric (through the registry export today, and through the studio CLI, the MCP metrics
catalog and the GUI tooltip once R6-199 shows it) sees one validity card for that metric: the construct it estimates,
its evidence status (`checked`, `literature-only` or `unchecked`), the reference that backs the status, its known failure
modes and the fixed interpretation `diagnostic, not quality`.

**Why this priority**: Paper reason C13-R1 says whether a metric captures its construct must be checked per metric; the
product has to say, per metric, what was checked and what was not, so no reader takes an unchecked metric as validated
or any metric as a quality score.

**Independent Test**: Run `core.r6_metric_validity`; it enumerates every registered metric and checks its card.

**Acceptance Scenarios**:

1. **Given** the metric registry, **When** `core.r6_metric_validity` enumerates it, **Then** every registered metric
   (100%) has a card whose construct, evidence status, reference, known failure modes and interpretation are all
   non-empty, and the interpretation reads exactly `diagnostic, not quality`.
2. **Given** a metric with no validity check stated in docs/lab/paper, **When** its card is read, **Then** its evidence
   status is `unchecked` (never `checked` or `literature-only`).
3. **Given** one of the five metrics that passed the X6 known-groups check in docs/lab/paper/experiments.md
   (`melody.phrase_development`, `melody.leap_recovery`, `harmony.chord_tone_ratio`, `melody.stepwise_ratio`,
   `melody.motif_recurrence`), **When** its card is read, **Then** its evidence status is `checked` and its reference
   cites `docs/lab/paper/experiments.md` X6.
4. **Given** a card (negative case) that is missing or has an empty field, **When** the card check runs on it, **Then**
   the check reports the metric id and the missing field and fails.
5. **Given** a card (negative case) that claims `checked` without a cited check (reference empty or not naming a
   docs/lab/paper check), or a metric outside the cited X6 set claiming `checked`, **When** the card check runs on it,
   **Then** the check reports the metric id and fails.

---

### User Story 2 - The validity table is generated from the registry and stays equal to it (Priority: P1)

An experiment runner or reviewer opens docs/lab/engineering/rounds/round6/metric-validity.md and reads one row per
registered metric with the card fields and a count per evidence status; the table is generated from the registry
export, never hand-edited, and a stale table fails a test.

**Why this priority**: The table is the evidence file of this feature and the reference experiments cite; if it drifts
from the registry it misstates what was validated.

**Independent Test**: Run `governance.r6_metric_validity_table`; it re-renders the table from the registry export with
`python -I` and compares it with the committed file.

**Acceptance Scenarios**:

1. **Given** the committed registry export and the committed table, **When** `governance.r6_metric_validity_table`
   runs, **Then** it passes and reports the number of metrics, which equals the registry count.
2. **Given** a table whose content differs from the registry (negative case: a row removed, a status changed, a metric
   added to the registry without regenerating), **When** the check runs, **Then** it fails naming the difference.
3. **Given** a registry export in which a metric has no card or claims `checked` without a cited check (negative case),
   **When** the check runs, **Then** it fails naming the metric.

### Edge Cases

- A metric that X6 tested but could not pass or measure (`melody.interval_entropy` and `rhythm.accent_alignment`
  misassigned, `interval.gap_fill` not measurable through the CLI) stays `unchecked`; the X6 result is stated in its
  known failure modes instead.
- A metric that failed an earlier check stated in docs/lab/paper (leap recovery and phrase development narrowly failed
  MG-287 per X6) keeps `checked` from X6 and names the earlier disagreement as a known failure mode.
- A new metric added to the registry later without a card makes both tests fail until its card is filled (as
  `unchecked` at least) and the table regenerated.
- No metric receives `literature-only` in this feature: the registry's source statements name feature vocabulary and
  inspiration, not a validation of the construct; the status exists for later features (R6-147).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every registered metric MUST carry exactly one validity card with these fields: construct, evidence
  status, reference, known failure modes and interpretation.
- **FR-002**: The evidence status MUST be one of `checked`, `literature-only` or `unchecked`.
- **FR-003**: The interpretation MUST read `diagnostic, not quality` for every metric.
- **FR-004**: A metric MUST be `checked` only when docs/lab/paper states a passed check for it; in this feature that
  is exactly the five X6 known-groups passes, and the reference MUST cite `docs/lab/paper/experiments.md` X6. A cited
  check is a reference naming the docs/lab/paper document and the check (for example
  `docs/lab/paper/experiments.md X6`); a `checked` or `literature-only` card whose reference does not contain
  `docs/lab/paper/` is uncited and fails.
- **FR-005**: Every other metric MUST be `unchecked`; its reference names the registry source statement it already
  carries, and no status is invented.
- **FR-006**: The registry export (docs/metrics/metric-registry.json, already kept equal to the registry by
  `core.metric_baseline`) MUST include each metric's card, so the CLI and MCP surfaces of R6-199 can read it.
- **FR-007**: A generator run with `python -I` MUST render docs/lab/engineering/rounds/round6/metric-validity.md from
  the registry export: one row per metric in registry order with all card fields, plus a count per evidence status.
- **FR-008**: `core.r6_metric_validity` MUST fail when any registered metric lacks a complete card, has an invalid
  status, has a different interpretation, or claims `checked` without a cited check; it MUST include negative self-checks
  that prove each of these defects is detected.
- **FR-009**: `governance.r6_metric_validity_table` MUST fail when the committed table differs from the table rendered
  from the registry export, or when the export lacks a card or carries an uncited `checked`; it MUST include negative
  self-checks for each defect.
- **FR-012**: The existing metric catalog completeness check (`core.metric_catalog_target`) MUST count a missing or
  incomplete card as a field gap, so the catalog target cannot pass while a card is missing; the MG-287 metric validity
  harness stays unchanged.
- **FR-013**: Evidence MUST be written under `.autonomy/evidence/MG-646/`: for each named test the command, exit code,
  log sha256 and revision, plus the red-phase logs; the generated table is the feature's evidence file. Evidence
  contains no credentials, keys or personal paths.
- **FR-014**: The feature MUST add no new product exit code, diagnostic code or result verdict (the R6-061 exit-code
  table is unchanged); the two tests report defects with a nonzero exit and one line naming the metric id or the first
  differing table line.
- **FR-010**: Metric values, ids, order, the frozen baseline snapshot and every existing registry field MUST stay
  unchanged; the card is additive.
- **FR-011**: The card data MUST live in the Qt-free core (mg_core), add no network access and need no provider; the
  feature is offline and costs 0 USD.

### Key Entities

- **Metric card**: per registered metric; construct (what property the metric estimates), evidence status, reference
  (where the status is backed), known failure modes, interpretation (`diagnostic, not quality`). It is the only metric
  metadata layer for validity: later features (R6-138 relation declarations, R6-147 documentation cards) add fields to
  it instead of creating a separate table.
- **Validity table**: the generated document docs/lab/engineering/rounds/round6/metric-validity.md.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of registered metrics (118 at the time of writing) have a complete card.
- **SC-002**: Exactly 5 metrics are `checked`, each citing the X6 check; 0 metrics carry `checked` or `literature-only`
  without a cited docs/lab/paper check; all others are `unchecked`.
- **SC-003**: The committed validity table equals the table rendered from the registry export
  (docs/metrics/metric-registry.json, itself kept equal to the registry by `core.metric_baseline`) byte for byte after
  line endings are normalised to LF, and its row count equals the registry count.
- **SC-004**: Both named tests pass in the Release suite, and each negative self-check detects its planted defect (100%).
- **SC-005**: The frozen baseline snapshot and all existing metric tests stay green (no metric value changes).

## Assumptions

- Status sources are limited to docs/lab/paper (X6 in experiments.md and deviations.md) and the registry itself; no new
  literature search (R6-006 clarification Q1).
- Surfaces (studio CLI, MCP metrics catalog, GUI tooltip) are out of scope and belong to R6-199.
- The construct of a metric is stated from the registry's own description of what a higher value means, so no new
  claim is made.
- The predecessor R6-001 (MG-644, bootstrap) may still be unmerged; this feature touches disjoint files.
