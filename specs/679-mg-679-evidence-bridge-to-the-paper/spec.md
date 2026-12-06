# Feature Specification: Evidence bridge to the paper

**Feature Branch**: `feat/mg-691-album-export-commands` (feature group of slot 8)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-679 (R6-058), theme T1 (Experiment harness and evidence flow); informs paper reason C20-R3 (inventory.md;
moves no claim reason). Spec Kit prompts: docs/lab/round6/prompts.md#r6-058. Predecessor MG-666 (R6-002 runner, pass).
Kind: research-only (scripts, tests and docs; no product change).

## Clarifications

### Session 2026-12-06

- Q: Who edits the paper? → A: Only the research lead. The registry and tables are inputs the research lead reads;
  this feature writes nothing under docs/lab/paper/ (FR-008).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One registry of every experiment result (Priority: P1)

The research lead, before writing results into the paper, opens one registry that lists every preregistered experiment
entry (E-NN) of docs/lab/round6/experiments-r6.md: its evidence weight, claim family, the claims and reasons it
informs, its status (not run, not estimable, run) and, for run entries, the outcome, primary estimate, interval, raw p,
minimum detectable effect and the hashes of the result and manifest files it came from. Null and contrary results
appear exactly like supporting ones, so nothing is selected.

**Why this priority**: the paper may only cite results that flow from the recorded files without selection (C20-R3).

**Independent Test**: `governance.r6_results_registry` builds the registry from synthetic result folders with every
outcome and checks every entry is listed with the values of its files.

**Acceptance Scenarios**:

1. **Given** the frozen experiment entries and result folders with outcomes support, null, contrary, not_estimable
   and not_run, plus entries without any result folder, **When** the registry is written, **Then** it lists every
   entry once, in entry order, with weight, family, status and outcome taken from the files (no result folder: status
   not run).
2. **Given** a run entry, **When** the registry is written, **Then** its row carries the primary estimate, interval,
   raw p and MDE of its result file and the SHA-256 of its result and manifest files.
3. **Given** the registry, **When** the paper tables are rendered, **Then** they are produced from the result files
   only (one row per entry, null and contrary results included) and equal the committed rendering.

### User Story 2 - A missing or changed result is detected (Priority: P1)

A feature agent or the lead runs the registry check; it fails when the committed registry or tables drift from the
result files.

**Why this priority**: a result that silently disappears or changes outcome is the selection the bridge must prevent.

**Independent Test**: the same governance test plants each failure in a copy of the synthetic set.

**Acceptance Scenarios**:

1. **Given** a committed registry without the row of an entry that has a run result, **When** the check runs,
   **Then** it fails naming that entry.
2. **Given** a committed registry whose outcome for an entry differs from the result file, **When** the check runs,
   **Then** it fails naming the entry and both outcomes.
3. **Given** a result file whose entry hash, weight or family differs from the frozen entry, or a result folder for an
   unknown entry, or a result without its manifest, **When** the registry is built, **Then** the check fails naming
   the problem.
4. **Given** the repository as committed, **When** the check runs, **Then** it passes (the committed registry and
   tables equal a fresh build).

### Edge Cases

- No result folder exists yet for any entry: every entry is listed as not run (the state of the repository today).
- A not_estimable result has no estimate: its row shows the reason, never an effect size.
- A not_run result (refused run) counts as not run, with its reason.
- Values are copied, never recomputed or rounded differently from the result file; no adjusted p is ever listed
  (Holm runs once, in R6-090).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The registry MUST list every E-NN entry of the frozen experiments file exactly once, in entry order.
- **FR-002**: Each row MUST carry: entry id, title, evidence weight (contrast, census, check, by_construction or
  reanalysis as the entry states), claim family (or none), claims and reasons, reasons it may move, status (`not_run`,
  `not_estimable`, `run`), outcome (`support`, `null`, `contrary`, `not_estimable`, `not_run` or none when no result
  exists), primary estimate, interval, raw p, MDE, reason (not run or not estimable), and the SHA-256 of result.json
  and manifest.json.
- **FR-003**: Status and every value MUST come from the result files only; no value is entered by hand or selected.
- **FR-004**: The registry MUST be validated against the files: result entry id and entry hash equal the frozen entry;
  weight and family equal the entry; the manifest outcome equals the result outcome; a result folder for an unknown
  entry and a result without manifest are problems.
- **FR-005**: The registry MUST render the paper tables (one table of all entries; null, contrary and not estimable
  rows included) from the registry only.
- **FR-006**: A check mode MUST compare the committed registry (registry.json) and tables (registry.md) under
  docs/lab/engineering/rounds/round6/results/ with a fresh build and fail on any difference, naming missing entries
  and changed outcomes.
- **FR-007**: The named test `governance.r6_results_registry` MUST run the self-test (synthetic results with every
  outcome and every planted failure) and the check of the repository.
- **FR-008**: The feature is offline only (0 USD, no network, no provider) and edits nothing under docs/lab/paper/
  (only the research lead edits the paper).

### Key Entities

- **Registry**: schema `mg.r6.results_registry/1`; rows per entry; problems list (must be empty).
- **Row**: the fields of FR-002.
- **Tables**: registry.md rendered from the registry.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of frozen entries appear in the registry (42 today), each exactly once.
- **SC-002**: 100% of planted failures (missing row, changed outcome, hash mismatch, unknown entry, missing manifest)
  fail the check with a message naming the entry.
- **SC-003**: The committed registry and tables equal a fresh build (0 differences).
- **SC-004**: `governance.r6_results_registry` passes; its log is kept under `.autonomy/evidence/MG-679/`.

## Assumptions

- Result folders are `docs/lab/engineering/rounds/round6/results/E-NN/` as the runner writes them (result.json,
  manifest.json).
- "Title" is the bold first line of the entry.
