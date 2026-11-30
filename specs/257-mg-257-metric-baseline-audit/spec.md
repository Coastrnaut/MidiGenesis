# Feature Specification: MG-257 Metric baseline audit

**Feature Branch**: `worktree-agent-a294d65e9bdf6786d` (spec directory `257-mg-257-metric-baseline-audit`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-257 Metric baseline audit: Inventory the 39 existing metrics with formulas, polarity/direction, units, target range, confidence rule, unknown conditions, scope and overlap/redundancy classification; distinguish raw descriptors from preference (conformance) scores. Freeze the 39 IDs, definitions and their exact values on fixed reference fixtures as a regression fixture; never change their values or names. Provide a versioned metric registry from which the total metric count is queryable, a generated baseline report, and Qt-free regression checks. Acceptance: No silent metric renaming; baseline report and versioned schema."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Should the existing 39-metric list returned to current consumers (composite scores, export quality JSON, GUI) grow when new metrics are registered? → A: No. The round-1 catalog and computation stay exactly as they are; new metrics are reachable only through the registry and an "all metrics" query, so existing outputs and export hashes do not change.
- Q: What happens when a later feature wants to improve a baseline metric's formula? → A: It must register a new ID (or a new version under a new ID); a baseline entry is never edited, and the frozen fixture may only be regenerated together with a schema-version bump in a separately reviewed change.
- Q: Is a numeric tolerance allowed when comparing frozen values? → A: No. Values are rendered with round-trip-exact precision and compared byte for byte; if Debug and Release ever disagreed this would be recorded as a blocker rather than loosened.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know exactly what each baseline metric measures (Priority: P1)

A composer, reviewer or later feature author needs one authoritative inventory of the 39 round-1
metrics: what each one computes (formula), in which units, over what scope, what "higher" means,
which advisory target range applies, how confidence is derived, when the metric is reported as
unknown, and whether it is a neutral raw descriptor or a conformance/preference score.

**Why this priority**: Every later metric feature (MG-258..MG-276) must prove it is not redundant with
the baseline; that is impossible without a precise baseline inventory.

**Independent Test**: Query the registry: it lists exactly the 39 baseline IDs in their original
order, every entry has non-empty formula, units, direction, scope, unknown rule, confidence rule,
kind and overlap classification, and the generated report contains one row per metric.

**Acceptance Scenarios**:

1. **Given** the registry, **When** the baseline entries are listed, **Then** there are exactly 39, with IDs and order identical to the round-1 catalog.
2. **Given** any baseline entry, **When** it is inspected, **Then** formula, units, direction, target range, scope, confidence rule, unknown conditions, kind (descriptor or conformance) and overlap class are all present.
3. **Given** the generated baseline report, **When** it is compared with the registry, **Then** it is current (not stale) and lists every metric with its classification.

---

### User Story 2 - Detect any silent change to baseline values or names (Priority: P1)

The project owner needs a regression guard proving that later work never renames, removes or
changes the value of a baseline metric on fixed reference material.

**Why this priority**: The round-2 plan requires preserving the 39 baseline metric IDs and values;
a silent drift would invalidate all historical comparisons.

**Independent Test**: Recompute the 39 metrics on the fixed reference fixtures and compare the
canonical text rendering with the frozen fixture byte for byte; rename an ID or perturb a value in a
scratch copy of the fixture and confirm the check fails and names the metric and fixture.

**Acceptance Scenarios**:

1. **Given** the frozen baseline fixture and unchanged code, **When** the regression check runs in a full build and in the Qt-free core build, **Then** every value is byte-identical.
2. **Given** a fixture copy with one renamed ID or one changed value, **When** the check runs against it, **Then** it fails and reports the fixture name and metric ID.
3. **Given** the reference fixtures include empty, single-note and drums-only material, **When** metrics are computed, **Then** the unknown flags are frozen too (unknown is never recorded as zero).

---

### User Story 3 - Query the total number of registered metrics (Priority: P2)

Planning, documentation and the MG-275 catalog target need the total registered metric count,
including metrics added after the baseline, from one source with a schema version.

**Why this priority**: The round-2 target (>=100 nonredundant metrics) is counted from the registry.

**Independent Test**: Ask the registry for its count and schema version; the count equals the number
of unique IDs, and baseline entries are flagged as baseline.

**Acceptance Scenarios**:

1. **Given** the registry, **When** the count is queried, **Then** it equals the number of unique registered IDs and is at least 39.
2. **Given** the registry, **When** the schema version is queried, **Then** a non-empty versioned identifier is returned and is written into the generated report and registry export.

### Edge Cases

- Empty composition, single note and drums-only material: baseline unknown/known status must be frozen exactly as currently produced.
- Floating-point rendering must be exact (round-trip precision) so equality is byte-level, not tolerance-based.
- Line-ending differences of a checked-out fixture (CRLF vs LF) must not cause false failures.
- Debug and Release builds must produce identical frozen text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST expose a metric registry carrying, for each metric: ID, category, family, version, baseline flag, kind (descriptor vs conformance/preference), formula, units, direction, advisory target range, scope, confidence rule, unknown conditions, overlap classification and fixture reference.
- **FR-002**: The registry MUST list the 39 baseline metrics with IDs and order identical to the round-1 catalog; the round-1 catalog and computation MUST remain unchanged.
- **FR-003**: The registry MUST expose a schema version and the total count of registered metrics.
- **FR-004**: A fixed set of reference fixtures (hand-constructed material plus the canonical progressive-trance reference song) MUST be defined in the Qt-free core.
- **FR-005**: The 39 baseline values, confidences and unknown flags on every reference fixture MUST be frozen in a committed regression fixture using round-trip-exact numeric rendering.
- **FR-006**: A Qt-free regression check and a unit test MUST fail on any renamed, missing, added-to-baseline or value-changed baseline metric, naming the fixture and metric.
- **FR-007**: A baseline report and machine-readable registry export MUST be generated from the registry and checked for staleness by the test suite.
- **FR-008**: The overlap classification MUST identify baseline pairs sharing inputs or strongly overlapping, so later features can justify non-redundancy.
- **FR-010**: The round-1 metric list consumed by composite scores, exports and the GUI MUST remain the 39 baseline metrics; additional metrics are exposed only through the registry/all-metrics query.
- **FR-011**: Baseline entries MUST NOT be edited; formula changes require a new ID, and fixture regeneration requires a schema-version bump.
- **FR-009**: Metric values MUST be documented as explained estimates, never as measures of taste or quality.

### Key Entities

- **Metric specification**: the registry entry describing one metric (fields in FR-001).
- **Reference fixture**: a named, deterministic composition used only for regression.
- **Baseline snapshot**: canonical text of (fixture, metric ID, value, confidence, unknown) lines.
- **Baseline report / registry export**: generated human- and machine-readable views of the registry.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 39 of 39 baseline metrics are inventoried with all required fields populated (0 empty fields).
- **SC-002**: The regression check reports 0 differences on unchanged code in both the full and the Qt-free build, Debug and Release.
- **SC-003**: 100% of planted mutations (renamed ID, changed value, flipped unknown flag) are detected.
- **SC-004**: The registry count is queryable and equals the number of unique IDs; the report is regenerated with 0 stale differences.

## Assumptions

- "Values" means the normalized value, the confidence and the unknown flag returned today; explanations are human text and are not frozen.
- The canonical reference song (progressive trance, seed 2026) is a preserved baseline fixture; generator changes must preserve it independently, so including it is safe.
- Advisory target ranges are genre-neutral documentation defaults, not optimisation goals; genre-conditioned targets remain in the weight profiles.
- Dependency MG-256 is a generator-UX feature on a parallel branch; this audit does not depend on its code (recorded divergence: independent work).
