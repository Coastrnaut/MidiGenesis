# Feature Specification: MG-275 Metric catalog target

**Feature Branch**: `worktree-agent-ace89066549200fa2` (spec directory `275-mg-275-metric-catalog-target`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-275 Metric catalog target: Register at least 100 distinct meaningful metrics total after dedup, with formula, bounds, direction, confidence, source and tests. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Count unique IDs and coverage; metric estimates not claims of quality. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (audit and documentation of the existing registry; offline).

- Q: How is "distinct after deduplication" counted? → A: Union of registry ids where every "high-overlap: a, b" declaration merges the metric with each named partner (transitively); the number of resulting groups is the distinct count. "shared-input" and "independent" do not merge. Current: 110 unique ids, 4 merged pairs, 106 distinct.
- Q: What is the source of a metric and where is it stored? → A: A per-metric source statement assigned from the metric's family, quoting the register identifiers cited in that family's research (or the register feature map) and "original implementation"; for the round-1 baseline "round-1 original formula (MG-257 audit); vocabulary S030, S031". Exported as a new `source` field in the registry JSON and a column in the generated catalog; the schema identifier stays `mg.metrics.v1` (additive field, schema document updated).
- Q: Which fixtures prove that a metric is exercised? → A: Known (not unknown) on at least one of the frozen metric reference fixtures or the MG-273 synthetic calibration pieces (symbolic metrics), and on at least one rendered reference fixture for audio descriptors.
- Q: What counts as "named by a test"? → A: The metric id string occurs in at least one file under `tests/` other than `tests/fixtures/` (unit tests, oracles, tools, support), or, for baseline metrics, in the frozen baseline oracle `tests/fixtures/metrics/baseline_v1.txt` (the regression oracle of `core.metric_baseline`); metrics named only by that oracle are listed separately by the check. Implementation finding (autonomous, reversible): 8 baseline metrics were named only by the frozen oracle; two of them gained analytic tests, the remaining six are reported as "frozen-baseline-only".
- Q: Where is the target enforced and how does it fail? → A: A Qt-free check (`metric_tool catalog-check <repo root>`, CTest `core.metric_catalog_target`, run in every preset including core-only) that prints the summary and exits non-zero naming each failure ("distinct after dedup N < 100", "<id>: missing <field>", "<id>: not named in tests/"); a QtTest suite covers the summary API, negative cases on modified spec lists and the fixture coverage.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Verified catalog target (Priority: P1)

A product owner needs evidence that the round-2 target of at least 100 distinct, meaningful metrics is met, counted
honestly: unique identifiers, and the number that remains after merging metrics the catalog itself declares as
highly overlapping, so that near-duplicates are not counted twice.

**Why this priority**: The target is a round-2 acceptance gate; counting identifiers alone would reward renamed
duplicates.

**Independent Test**: the catalog summary reports registered entries, unique identifiers and the count after
deduplication, lists every merged group, and a regression check fails as soon as the count after deduplication
falls below 100.

**Acceptance Scenarios**:

1. **Given** the registry, **When** summarized, **Then** unique identifiers, distinct-after-deduplication count and merged groups are reported, and distinct-after-deduplication >= 100.
2. **Given** a registry that would fall below 100 after deduplication (simulated), **Then** the target check fails with a message naming the shortfall.
3. **Given** a duplicated identifier, **Then** it is counted once and reported.

---

### User Story 2 - Complete documentation per metric (Priority: P1)

A reviewer wants every metric to carry its formula, units, bounds (normalized range and advisory target range),
direction (what a higher value means, never "better"), confidence rule, unknown rule, source and fixtures, so
each metric can be audited.

**Acceptance Scenarios**:

1. **Given** the registry, **Then** 100% of metrics have every field present and valid; any gap is reported by metric and field.
2. **Given** the generated catalog documents, **Then** they show the source of every metric and the target summary, and they are regenerated and checked for staleness.
3. **Given** any metric, **Then** its direction text never claims "better" or quality.

---

### User Story 3 - Test coverage per metric (Priority: P1)

A reviewer wants every registered metric to be exercised: computed and known (not unknown) on at least one
reference fixture, and named by at least one test or oracle.

**Acceptance Scenarios**:

1. **Given** the reference fixtures, **Then** every symbolic metric is known on at least one of them, and every audio descriptor is known on at least one rendered fixture.
2. **Given** the test sources, **Then** every metric identifier appears in at least one test or oracle file.

### Edge Cases

- A metric overlapping with a partner that in turn overlaps a third forms one merged group (transitive).
- "Shared-input" overlaps do not merge metrics; only "high-overlap" does.
- An empty registry or a registry with an empty field fails the audit with explicit messages.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Report registered entries, unique identifiers, distinct-after-deduplication count (high-overlap groups merged transitively), merged groups, counts per family and per kind.
- **FR-002**: Enforce distinct-after-deduplication >= 100 with a check that runs in every build configuration, including the Qt-free one.
- **FR-003**: Every metric carries a source statement referring to the research register or stating original project work; it is exported in the machine-readable registry and the generated catalog.
- **FR-004**: Audit every metric for formula, units, direction (no "better"), bounds (0 <= low <= high <= 1), confidence rule, unknown rule, source, fixture and overlap partners; report gaps by metric and field.
- **FR-005**: Verify every metric is known on at least one reference fixture and named in at least one test or oracle file.
- **FR-006**: Metric values, the frozen baseline, metric identifiers and order are unchanged; the registry schema change (added source field) is additive and documented.
- **FR-008**: Deduplication rule, source assignment, fixture coverage, test-name coverage and enforcement exactly as in Clarifications.
- **FR-007**: Catalog documents state that metric values are estimates of measurable properties, not claims of quality.

### Key Entities

- **Catalog summary**: registered, unique, distinct after deduplication, merged groups, per-family and per-kind counts, incomplete entries, target met.
- **Metric source**: register identifiers and/or "original project formula" statement per metric.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Distinct metrics after deduplication >= 100 (current registry: 110 unique, 106 after merging 4 high-overlap pairs).
- **SC-002**: 100% of metrics pass the field audit (0 gaps).
- **SC-003**: 100% of metrics known on at least one reference fixture and named in at least one test or oracle file.
- **SC-004**: Baseline 0 differences; metric values unchanged; generated documents current.

## Assumptions

- "Meaningful" is evidenced by the per-metric formula, direction, overlap analysis and tests recorded since MG-257; this feature audits and enforces, it does not add metrics.
- Non-goals: no new metric, no change to formulas or values, no quality ranking of metrics.
- Offline, deterministic; no new dependency.
