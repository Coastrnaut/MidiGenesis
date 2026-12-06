# Feature Specification: Metric validity surfaces: studio, MCP catalog and GUI tooltip

**Feature Branch**: `feat/mg-705-730-metric-verification`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-730 (R6-199) Metric validity surfaces: studio, MCP catalog and GUI tooltip. Why: theme T2 (Research instruments in CLI and MCP); informs paper reasons C13-R1 (moves no claim reason). Who: the person using the MidiGenesis studio GUI. What must be true when done: the validity status is visible wherever a metric value is shown (C13-R1). Acceptance scenarios: every metric's card appears in the studio output, the MCP catalog and the tooltip with identical text; a metric marked `unchecked` shows `unchecked` everywhere. Failure that must be detectable: a surface shows a status that differs from the registry card, or omits it."

## Clarifications

### Session 2026-12-06

- Q: Does the GUI change beyond text? → A: Tooltip text only in the existing evaluation view (Compare metrics); keyboard focus shows the same text; no colour-only cue.
- Q: Where does the command live? → A: A studio handler file collected by the studio_*.cpp glob; no CMake edit.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The card of a metric on the command line (Priority: P1)

A person or agent asks the studio command line for one metric's validity card: `midigenesis_ws studio metrics card
<id> --json` prints the registry card (construct, evidence status, reference, known failure modes, the reading
"diagnostic, not quality"), its one-line card text and the metric's relation declarations. Where the studio prints
metric values (the seed-variance report of `studio analyze seeds`), each value row carries the metric's evidence status.

**Why this priority**: the status must travel with the value; a value without its status invites reading it as quality.

**Independent Test**: `cli.r6_studio_metric_card` runs the card command for every registered metric through the real
executable and compares each card with the committed registry export.

**Acceptance Scenarios**:

1. **Given** any registered metric id, **When** `studio metrics card <id> --json` runs, **Then** exit 0 and the result's
   card fields equal the registry card and the card text equals the one card text of that metric.
2. **Given** a metric whose status is `unchecked`, **When** its card is printed, **Then** the status reads `unchecked`
   and the card text starts with `Validity: unchecked.`.
3. **Given** an unknown id, **When** the command runs, **Then** it fails with `studio.validation.unknown_metric` (exit 5)
   and prints no card; **Given** no id, **Then** it fails with `studio.usage.metric_id` (exit 2).
4. **Given** `studio analyze seeds`, **When** it reports metrics, **Then** every metric row carries `evidence_status`
   equal to the registry card's.

---

### User Story 2 - The card in the MCP metrics catalog (Priority: P1)

An agent browsing `metrics.catalog` over MCP sees, for every listed metric, the same card object and card text.

**Why this priority**: agents read metrics through MCP; the status must not be lost there.

**Independent Test**: `mcp.r6_metrics_catalog_validity` pages through the whole catalog and compares every item's card
with the registry card and the card text.

**Acceptance Scenarios**:

1. **Given** the catalog paged to the end, **When** every item is read, **Then** each item has a `card` object whose
   fields and text equal the registry card of that id, and every registered metric appears once.
2. **Given** the tool's output schema, **When** an item lacks the card, **Then** the output fails the schema check (the
   card is required).

---

### User Story 3 - The card as the tooltip in the evaluation view (Priority: P2)

In the studio's Compare metrics view, the metric name cell of every row shows the card text as its tooltip; when the
cell gets keyboard focus the same text is exposed as its accessible description and shown in the view's status line;
no colour-only cue is used.

**Why this priority**: the GUI is where the person reads values; the status must be visible without a mouse.

**Independent Test**: `ux.r6_metric_tooltip` (offscreen) compares every row's tooltip and accessible description with
the card text and moves keyboard focus to check the status line.

**Acceptance Scenarios**:

1. **Given** a comparison, **When** the table is filled, **Then** each metric cell's tooltip and accessible description
   equal the card text of that metric (the existing direction/range text follows it on the tooltip's next line).
2. **Given** keyboard focus moved onto a metric row, **When** the current cell changes, **Then** the status line shows
   the same card text.
3. **Given** an `unchecked` metric, **Then** the tooltip reads `Validity: unchecked.` at its start.

### Edge Cases

- A card field with no content (e.g. no reference) is shown as the registry gives it; the text never omits the status.
- Very long failure-mode text is not clipped in the CLI or MCP card (MCP limits apply to other fields only).
- Metrics of the audio family appear like every other metric (the card is registry data, not computed).
- GUI status line: a keyboard move onto a row shows that row's card text; a new Compare run puts the measurement summary
  back; a filter change that refills the table leaves the status line unchanged until the next row move.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One card text per metric MUST be derived from the registry card only:
  `Validity: <status>. <interpretation>. Construct: <construct>. Evidence: <reference>. Known failure modes: <failure modes>.`
  Fields are inserted verbatim (no trimming, no clipping; a field that ends in a period keeps it). Every surface MUST
  show this exact text; there is no second copy of card data.
- **FR-002**: The studio command `metrics card <id>|--all` (studio family mg.studio.cli/1, needs no song, read only) MUST
  print schema `midigenesis.r6.metric_card.v1` with id, family, kind, the card (construct, evidence_status, reference,
  known_failure_modes, interpretation, text) and the metric's relation declarations (MG-712); `--all` prints every
  card document in registry order (schema `midigenesis.r6.metric_cards.v1`).
- **FR-003**: Errors: `studio.usage.metric_id` (no id and no `--all`, or an id with `--all`; exit 2; more than one id is refused earlier by the command's catalog parameter schema as `studio.usage.params`, exit 2, MG-684), `studio.validation.unknown_metric` (exit 5).
- **FR-004**: Every metric row of `studio analyze seeds` MUST carry `evidence_status`.
- **FR-005**: Every item of the MCP tool `metrics.catalog` MUST carry the required `card` object (same fields and
  text); the tool count is unchanged; the MCP goldens are regenerated for the changed tool definition.
- **FR-006**: The Compare metrics view (the existing evaluation view; no new widget, text only) MUST put the card text in the metric cell's tooltip (first line) and accessible
  description, and show it in the status line when keyboard focus lands on a row; no colour-only cue.
- **FR-007**: The command is a studio handler file picked up by the existing studio source glob (no build-file edit); it appears in the studio command catalog with its record (params, output schema, examples) and
  the generated catalog page is regenerated.
- **FR-008**: Offline only, zero outbound connections, 0 USD; CLI and MCP surfaces stay Qt-free; the card text
  function lives in the Qt-free core.

### Key Entities

- **Metric card** (registry, MG-646): construct, evidence status, reference, known failure modes, interpretation.
- **Card text**: the one-line rendering of FR-001.
- **Card document** (`midigenesis.r6.metric_card.v1`): id, family, kind, card, relations.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 118 of 118 registered metrics (all) show a card equal to the registry card on all three surfaces.
- **SC-002**: The card text is byte-identical across the studio output, the MCP catalog and the tooltip for every metric.
- **SC-003**: Every `unchecked` metric shows `unchecked` on all three surfaces (0 mismatches).
- **SC-004**: A planted surface defect (a card field altered or missing) is reported by the tests.
- **SC-005**: `cli.r6_studio_metric_card`, `mcp.r6_metrics_catalog_validity` and `ux.r6_metric_tooltip` pass.

## Assumptions

- The registry export `docs/metrics/metric-registry.json` (kept fresh by `core.metric_baseline`) is the reference the
  CLI test compares against.
- "Wherever a metric value is shown" covers the studio family's printed values (`studio analyze seeds`), the MCP
  metrics catalog and the Compare metrics view; the legacy `midigenesis analyze` text output is outside this feature.
