# Feature Specification: Metric documentation cards

**Feature Branch**: `feat/mg-714-733-multiverse-cards`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-733 (R6-147) Metric documentation cards. Why: theme T25 (Metric construct validity);
informs paper reasons C13-R1, C13-R2, C14-R1 (moves no claim reason). Who: people and agents using the MidiGenesis CLI
and MCP tools, and experiment runners. Behaviour: each metric documents its definition, unit and validity status in one
place, and the status changes only with a cited result (C13-R1). Basis: Yang & Lerch 2020,
doi:10.1007/s00521-018-3849-7. Acceptance: 100% of registered metrics have a card; every non-`untested` verdict cites a
result file and its entry hash; a card never states a quality reading; card JSON is byte-identical across two runs.
Failure that must be detectable: a card claims a verdict without a cited result, or a registered metric has no card.
Named tests: core.r6_metric_cards, cli.r6_metric_cards_results."

## Clarifications

### Session 2026-12-06

- Q: Is this a duplicate of R6-006 (the metric registry)? → A: No: R6-006 is the registry; this adds definition fields, result fields and citations to the existing card of every registered metric.
- Q: Does this feature add a GUI? → A: None; the cards are CLI JSON and Markdown pages (the existing tooltip text is unchanged).
- Q: Is there a second card command? → A: No: R6-199 (MG-730) owns `studio metrics card`; this extends it with `--results <file>` (repeatable) and `--markdown <folder>` (with `--overwrite`).
- Q: Which output formats? → A: JSON (source of truth) plus generated Markdown, one file per metric and an index.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One complete card per metric (Priority: P1)

A person or agent using `midigenesis_ws studio metrics card <id>` (or `--all`) wants, in one place, what a metric
computes and how far it has been validated: its definition (formula), unit, scope, direction, unknown conditions and
source; its validity record (construct, evidence status, known failure modes, "diagnostic, not quality"); its declared
metamorphic relations; and its validity results (relation verdicts, known-groups sensitivity, monotonicity, redundancy
cluster and closest partners), each `untested` until a result file supports it.

**Why this priority**: reason C13-R1 needs every metric documented with its evidence, and readers must never mistake a
metric for a quality score.

**Independent Test**: render every registered metric's card without any result file.

**Acceptance Scenarios**:

1. **Given** the registry, **When** every card is rendered, **Then** there is exactly one card per registered metric
   (100%), each with the definition fields, the validity record and the relation declarations.
2. **Given** no result file, **When** a card is rendered, **Then** every result field reads `untested` and cites nothing.
3. **Given** any card, **When** its text is read, **Then** it states "diagnostic, not quality" and contains no quality
   reading (no "better", "worse", "good", "bad", "quality score", "higher quality", "lower quality").
4. **Given** the same inputs, **When** cards are rendered twice, **Then** the JSON is byte-identical.

---

### User Story 2 - A verdict changes only with a cited result (Priority: P1)

An experiment runner has result files of the validity experiments (E41 metamorphic census, E43 known groups and graded
levels, E44 effective number) and renders the cards with them; the lead verifying evidence must be able to follow each
verdict to its file.

**Why this priority**: a verdict without a source would be an unbacked claim (C13-R1, C14-R1).

**Independent Test**: planted result files with and without entry hashes.

**Acceptance Scenarios**:

1. **Given** a planted result file naming its entry hash and a verdict for a metric, **When** the cards are rendered
   with it, **Then** that metric's field shows the verdict (with interval where the result has one) and cites the file
   path, the file's sha256 and the entry hash; the other metrics stay `untested`.
2. **Given** a planted result file without an entry hash (or with a verdict outside the allowed words), **When** the
   cards are rendered with it, **Then** the command refuses with a validation error (exit 5) and prints no card.
3. **Given** a result file naming a metric that is not registered, **When** the cards are rendered, **Then** the
   command refuses with a validation error (exit 5).
4. **Given** the same result files, **When** the cards are rendered twice, **Then** the JSON is byte-identical.

---

### User Story 3 - Reader-facing pages (Priority: P2)

The paper and readers need the same cards as Markdown: one page per metric and an index under
docs/lab/engineering/rounds/round6/metric-cards/.

**Why this priority**: the cards are cited from the paper's metric tables (MG-807 later fills them with results).

**Independent Test**: write the pages into a folder and compare with the committed pages.

**Acceptance Scenarios**:

1. **Given** an existing folder, **When** `studio metrics card --all --markdown <folder>` runs, **Then** it writes one
   page per registered metric and an index listing every metric with its evidence status and result verdicts.
2. **Given** the committed pages, **When** they are compared with a fresh rendering without result files, **Then** they
   are identical.
3. **Given** a folder where a page already exists, **When** the command runs without `--overwrite`, **Then** it refuses
   (exit 7) and writes nothing; with `--overwrite` it replaces the pages. A missing folder is refused (exit 3).

### Edge Cases

- A result file lists a metric more than once: refused (exit 5).
- Two result files give the same field of the same metric: refused (exit 5); one source per field.
- A result field with an interval whose bounds are not numbers or are reversed: refused (exit 5).
- `--markdown` without `--all`: refused as a usage error (exit 2).
- A result file that cannot be read: exit 3; one that is not JSON or has the wrong schema: exit 5.
- A `--results` path that is absolute or leaves the working folder (`..`): refused as a usage error (exit 2), so no
  personal path reaches a card.
- A redundancy partner that is not a registered metric (or is the card's own metric), or a correlation outside
  [-1, 1]: refused (exit 5).
- A verdict of `untested` inside a result file: refused (exit 5); `untested` means no result.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every registered metric has exactly one card, available through `studio metrics card <id>|--all
  [--results <file>[,<file>...]]` (several files comma-separated in one value); there
  is no second card command and the MCP catalog and tooltip keep showing the same card text.
- **FR-002**: A card holds the definition fields (formula, unit, scope, direction, unknown conditions, source), the
  validity record (construct, evidence status, reference, known failure modes, "diagnostic, not quality"), the relation
  declarations and the result fields.
- **FR-003**: Result fields: per declared relation a verdict (`holds`, `fails` or `untested`); known-groups sensitivity
  and monotonicity verdicts (`supported`, `not_supported`, `undetermined` or `untested`) with estimate and interval when
  given; redundancy cluster and closest partners (with their correlation) or `untested`.
- **FR-004**: A field other than `untested` exists only with a citation: the result file path (as given, relative to the
  working folder, which is the repository root; forward slashes), the file's sha256 and the experiment entry hash; a result file without an entry hash, with an unknown
  verdict word, an unregistered metric, a repeated metric or a second source for one field is refused (exit 5).
- **FR-005**: No card states a quality reading; every card carries "diagnostic, not quality". A quality reading is
  any of the whole words or phrases `better`, `worse`, `good`, `bad`, `quality score`, `higher quality`, `lower
  quality` (any case) left after removing the negations `not a quality score` and `not quality`.
- **FR-006**: Card output is deterministic: the same registry and result files give byte-identical JSON.
- **FR-007**: `--markdown <folder>` (with `--all`) writes one page per metric (`<id>.md`) and an index (`index.md`); a missing folder exits 3, an
  existing page without `--overwrite` exits 7 and writes nothing, `--markdown` without `--all` exits 2.
- **FR-008**: The committed pages under docs/lab/engineering/rounds/round6/metric-cards/ equal a fresh rendering without
  result files.
- **FR-009**: Offline only: zero outbound connections, no provider, 0 USD; the card data comes from the registry and
  the given result files only; the core stays Qt-free.
- **FR-010**: The tests core.r6_metric_cards (every metric has a complete card, `untested` without results, no quality
  reading, committed pages current) and cli.r6_metric_cards_results (planted result files cited, refusals, byte-identical
  runs, Markdown writer) pass and keep their logs as evidence under `.autonomy/evidence/MG-733/`.

### Key Entities

- **Metric card**: the one per-metric record: definition, validity record, relation declarations, result fields.
- **Result field**: a verdict with optional estimate and interval, or a cluster with partners, plus its citation.
- **Citation**: result file path, file sha256, entry hash.
- **Result file**: a validity-results document written by an experiment, naming its entry hash and per-metric results.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of registered metrics have a card (count of cards equals the registry count).
- **SC-002**: 0 non-`untested` fields without a citation across all cards in every test run.
- **SC-003**: 0 cards with a quality reading.
- **SC-004**: Two renderings with the same inputs are byte-identical (JSON and Markdown).

## Assumptions

- The E41/E43/E44 result files do not exist yet; this feature defines the result-file shape the experiments write and
  ships planted files for its tests. The committed pages therefore read `untested` everywhere until MG-807.
- The existing card schema (`midigenesis.r6.metric_card.v1`) gains fields; existing fields are unchanged.
