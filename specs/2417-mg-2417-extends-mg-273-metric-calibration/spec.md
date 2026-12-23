# Feature Specification: Calibration distributions, a recorded screen reference set and genre-neutral ranges (MG-2417)

**Feature Branch**: `feat/spec-ahead-5` (spec directory `2417-mg-2417-extends-mg-273-metric-calibration`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2417 (R8-144), rule-8 extension of the passed MG-273 metric calibration, started under owner decisions
311 and 323 (group R7-G062, evaluation). AC-1: show the metric calibration domain distribution @ the evaluate output
(test backlog.r8_144.ac01). AC-2: record the reference set the screen threshold applies to @ originality_screen.json
(backlog.r8_144.ac02). AC-3 (research_a R-IDEA-6480): no test asserts that the catalogue target ranges are
genre-neutral; the statement is only generated document text (metric_registry.cpp:468, checked for staleness by
core.metric_baseline).

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

Autonomous run: answers are documented reversible defaults chosen under the owner's standing instruction, not owner approvals.

- Q: How is the reference set digest computed? → A: sha256 over the lines `label<TAB>provenance<TAB>version\n` of every source, sorted by label (so source order does not matter), where version is the stated version or the content sha256 the report already gives (MG-3807); written as `sha256:<hex>`.
- Q: How is the screen record requested? → A: `studio screen --record-reference-set`, engine option `ScreenOptions.recordReferenceSet`, bundle option `screenRecordReferenceSet` (default false); default outputs unchanged.
- Q: Which calibration profile does the distribution come from? → A: The one `evaluate.metrics` already uses (MG-1888 rich synthetic set, named by `calibration_set`); no other profile is computed.
- Q: Which weight profiles does the genre-neutral test cover? → A: Every built-in weight profile (`analysis::styleNames()` and the weight profile list), plus no profile; the assertion is on `findMetricSpec(id)->targetLow/targetHigh` and on `evaluate.metrics` advisory fields.
- Q: Where do the tests live? → A: AC-1 and AC-3 as mg_qt_tests slots in the MCP evaluation test (`backlog.r8_144.ac01`, `backlog.r8_144.ac03`); AC-2 as a core test `backlog.r8_144.ac02` calling the screen engine.

## Background

MG-273 fits per-style target distributions (quantiles, band, held-out coverage) from a synthetic calibration set, and
`evaluate.metrics` with a style reports only the band and a fit (below, within, above). A reader cannot see the
distribution behind the band. The originality screen reports its threshold and its calibration status, but not which
reference set the threshold was applied to as one recorded identity. The metric catalogue says its target ranges are
genre-neutral defaults, but nothing checks it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the calibration distribution (Priority: P1)

An agent or person evaluating a song for a style asks for the calibration detail and sees, per metric, the
distribution the band came from: known and total pieces, min, q10, q25, q50, q75, q90, max, the band, the held-out
coverage and whether the band is degenerate, under the existing `calibration_set` statement (synthetic, never
human-referenced).

**Why this priority**: AC-1.

**Independent Test**: `evaluate.metrics` with style `pop_rock` and `calibration_detail: true` gives, for every metric
with a sufficient target, a `calibration_distribution` whose quantiles equal the MG-273 profile's values for that
style and metric; without the flag, the output is byte-identical to today's.

**Acceptance Scenarios**:

1. **Given** a style and the flag, **Then** each item with a sufficient target carries `calibration_distribution`;
   items without one carry `calibration_distribution: {"sufficient": false, "known": k, "total": n}`.
2. **Given** no style, **Then** the flag is refused with `mcp.evaluate.calibration_needs_style`.
3. **Given** compact output with the flag, **Then** the distribution is still given (it is what was asked for).
4. **Given** no flag, **Then** the output and every value are unchanged.

### User Story 2 - The screen names its reference set (Priority: P2)

A person reading a screen report sees which reference set the threshold applied to: a `reference_set` block with the
number of sources, each source's label, provenance and version (the stated version or the content sha256 the report already
gives), and one digest over them, next to the threshold and its status.

**Why this priority**: AC-2.

**Independent Test**: screening one song twice against the same references gives the same digest; changing one
reference note changes it; reordering the sources gives the same digest; without the option the report is
byte-identical.

**Acceptance Scenarios**:

1. **Given** the option, **Then** the report has `reference_set` {count, sources[{label, provenance, version}] sorted by label, digest,
   threshold,
   threshold_status} and the bundle's `originality_screen.json` carries it when its option is set.
2. **Given** no sources (outcome not_screened), **Then** `reference_set` has count 0 and the digest of the empty set.
3. **Given** no option, **Then** the report and the bundle file are unchanged.

### User Story 3 - The catalogue ranges are genre-neutral (Priority: P1)

A test proves what the catalogue text says: the advisory target range of every registered metric is one fixed pair,
the same whatever style or weight profile is used, and the advisory ranges reported by `evaluate.metrics` are the same
for every style.

**Why this priority**: AC-3.

**Independent Test**: for every registry metric, `advisory_low`/`advisory_high` from `evaluate.metrics` equal the
registry's target range for every known style and with no style; the catalogue statement is present in the generated
text.

**Acceptance Scenarios**:

1. **Given** every style name and every weight profile, **Then** every metric's advisory range is the registry pair.
2. **Given** the generated catalogue document, **Then** it contains the genre-neutral statement.

### Edge Cases

- A style known only to the advisory table (no calibration target): items say `sufficient: false` with known 0.
- Degenerate bands: the distribution is shown with `band_degenerate: true`; the fit keeps the advisory fallback.
- Reference labels with tabs or new lines cannot occur (MG-669 label rules), so the digest text is unambiguous.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `evaluate.metrics` MUST accept `calibration_detail` (boolean) and, with a style, add the distribution of
  US1 read from the existing calibration profile; values, bands and fits are unchanged.
- **FR-002**: The screen MUST be able to record `reference_set` (US2) on request in `studio screen` and in the bundle.
- **FR-003**: A test MUST assert the genre-neutral advisory ranges (US3).
- **FR-004**: No metric value, band, threshold, registry row or stored score changes; outputs without the new options
  are byte-identical; offline; Qt-free core; no provider call.
- **FR-005**: Nothing here changes what the CHART reads. Any change to calibration data, bands, or ranges that the
  CHART or scoring would read **needs a research ruling** and is out of scope.

### Key Entities

- **Calibration distribution**: the per-style, per-metric target distribution, shown read-only.
- **Reference set record**: count, labelled versions, digest, threshold and status.

## Success Criteria *(mandatory)*

- **SC-001**: The quantiles shown equal the profile's to full precision for every sufficient target of the style.
- **SC-002**: The digest is stable across runs and source order and changes when one reference note changes.
- **SC-003**: Every registered metric's advisory range is identical across all styles and weight profiles.

## Assumptions

- "Evaluate output" is the `evaluate.metrics` tool (MCP and the studio hosts that expose it).
- "Domain distribution" is the per-style distribution of the calibration set (the domain = the style).
- About 3 h in total; split proposed per story.
