# Feature Specification: MG-290 Research iteration

**Feature Branch**: `worktree-agent-a01a3329e4e92e33b` (spec directory `290-mg-290-research-iteration`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-290 Research iteration: Repeat source review, prioritize evidence-based improvements, independently criticize results and update next experiments. Take the findings already recorded by MG-286 (comparative benchmark: planner gen.unknown_form failures on presets with inline form strings for P005/P008/P010/P016; missing chord map on the MGL path making O1/O2 unknown for A1/A2; A1 vs A0 on O3 opposite to H2) and MG-287 (validity study: energy arc fit unknown on reference material; phrase development, gap fill and leap recovery failing known-groups; leap recovery and accent alignment gameable) and turn them into a tracked, machine-readable research backlog (hypothesis, evidence references, counterevidence, planned change, status, next experiment). Fix the planner inline-form defect inside allowed core scope (src/generators formTemplate accepting inline label:bars specs), report the chord-map defect as needing src/ai or src/mgl changes (off limits). Re-run the tuning-set comparative benchmark and validity report, record before/after deltas honestly (tuning set only, no holdout, no human data). Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Research report with claims, counterevidence and reproducible artifacts. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. Genuine blockers (recorded, not worked
around): the chord-map defect needs `src/ai` or `src/mgl` changes, off limits for this run; the human study,
real-model arms and the holdout evaluation remain owner-run.

- Q: Where do the "before" numbers come from, and how stay they reproducible? → A: From the committed MG-286/MG-287 reports at the pre-fix revision `db37450`; the iteration record stores the extracted values plus that revision, and the checker re-extracts them from git when the object is available (otherwise it reports the before-check as skipped, never as passed).
- Q: Is the committed MG-286 benchmark report overwritten? → A: Yes. Its CTest regenerates sample cells (including P016, a fixed prompt), so the report at the same path must reflect current code; the MG-286 markdown gains an "Updated by MG-290" section with the new numbers, and the pre-fix report stays in git history at the recorded revision.
- Q: Which backlog statuses exist? → A: `open`, `fixed`, `reported` (needs an off-limits module; module named), `owner-blocked` (needs owner data, consent or hardware), `rejected` (hypothesis refuted, evidence kept). A `fixed` item needs a before/after record.
- Q: How are items prioritised? → A: P1 = blocks a preregistered primary outcome (O1..O3) or removes pairs; P2 = affects a secondary outcome or the critique fitness; P3 = interpretation/stability only.
- Q: Where do the artifacts live? → A: `docs/research/round2-backlog.json` (items and iteration records, schema `midigenesis.research_backlog`, version 1) and `docs/research/round2-iteration-1.md` (report); checker `scripts/research_backlog.py check`, with a negative-case test; both run as `governance.*` CTests.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Tracked research backlog built from recorded evidence (Priority: P1)

A maintainer wants every finding already recorded by the comparative benchmark (MG-286) and the metric validity
study (MG-287) turned into a backlog item that states a falsifiable hypothesis, the exact evidence it rests on
(file and field), the counterevidence or competing explanation, the planned change, the item's status and the
next experiment that would confirm or refute it. The backlog is machine-readable and checked, so an item cannot
cite evidence that does not exist or a source that is not in the research register.

**Why this priority**: The acceptance is "research report with claims, counterevidence and reproducible
artifacts"; the backlog is the report's core and every later round-2 decision reads it.

**Independent Test**: run the backlog checker on the committed backlog; it passes. Remove an item's
counterevidence, point an evidence reference at a missing file or cite an unregistered source: each is rejected
with a specific error.

**Acceptance Scenarios**:

1. **Given** the committed backlog, **When** the checker runs, **Then** it reports every item valid, every
   evidence path existing and every cited source registered.
2. **Given** an item without counterevidence, **When** the checker runs, **Then** it fails naming the item.
3. **Given** an item whose status is "fixed", **When** it has no before/after measurement reference, **Then** the
   checker fails.

---

### User Story 2 - Fix the inline-form planner defect and measure its effect (Priority: P1)

The round-1 planner fails with `gen.unknown_form` for presets whose form is an inline `label:bars,...` list
(prompts P005, P008, P010, P016 on the tuning set; 36 failed cells in A0/A1/A2). A maintainer wants the defect
fixed inside the allowed core scope, proven by a test that fails before and passes after, and wants the
benchmark re-run so the effect on the tuning-set comparisons is recorded as before/after deltas.

**Why this priority**: It is a concrete engineering defect that removes 12 prompt-seed pairs from every
comparison; fixing it changes the evidence base the backlog reasons about.

**Independent Test**: every catalogue preset's form resolves and the planner produces a plan for every preset;
the re-run benchmark reports 0 failed cells caused by form lookup.

**Acceptance Scenarios**:

1. **Given** a preset whose form is an inline list, **When** the planner plans from constraints naming it,
   **Then** a plan is produced whose sections equal the inline list.
2. **Given** a named form template (e.g. `pop`), **When** it is resolved, **Then** the result is identical to the
   previous behaviour (historical fixtures unchanged).
3. **Given** a name that is neither a template nor a valid inline list, **When** it is resolved, **Then** the
   error is `gen.unknown_form` (no name) or `gen.bad_form` (malformed inline list), never a silent default.

---

### User Story 3 - Honest before/after deltas and next experiments (Priority: P2)

A reviewer wants the iteration report to show, for each preregistered comparison and outcome on the tuning set,
the pair count, mean difference, effect size and p-value before and after the fix, plus the validity-study
changes, without any use of the holdout or human data, and with defects that could not be fixed in scope
reported with the module that needs changing.

**Why this priority**: Deltas make the iteration reproducible and auditable; it depends on Story 2.

**Independent Test**: the delta table can be regenerated from the before report (recorded revision) and the
committed after report; the checker compares the recorded "after" numbers with the committed reports.

**Acceptance Scenarios**:

1. **Given** the committed reports, **When** the checker runs, **Then** every "after" number in the iteration
   record equals the value in the committed benchmark and validity reports.
2. **Given** the chord-map defect, **When** the report is read, **Then** it is listed as "reported, not fixed"
   with the required module change and O1/O2 still unknown for A1/A2.

### Edge Cases

- An inline form string containing a malformed item (`intro:0`, `intro`) fails with `gen.bad_form`.
- A finding that the fix makes worse (e.g. an effect that shrinks or flips) is recorded as such, not dropped.
- Benchmark cells that still fail after the fix remain counted and listed with their errors.
- The backlog references a validity row that no longer exists after the re-run: the checker fails.
- The holdout prompt file is never read; a run against it is refused by the existing sealed-set rule.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The form resolver MUST accept an inline `label:bars,...` list where a template name is expected and
  return the same sections the inline parser returns; named templates MUST resolve exactly as before.
- **FR-002**: The planner MUST produce a plan for every catalogue preset (historical presets and genre profiles).
- **FR-003**: A regression test MUST fail before the fix (red log recorded) and pass after it.
- **FR-004**: The project MUST hold a machine-readable research backlog with, per item: id, title, origin feature,
  finding, hypothesis, evidence references (repository path plus locator), counterevidence, planned change,
  owning module, scope (in scope / needs off-limits module / owner-blocked), status, next experiment, sources.
- **FR-005**: The backlog MUST cover every recorded finding listed in the input (at least: inline-form failure,
  missing chord map, O3 direction vs H2, O3 unknown on reference material, three known-groups failures, two
  gameable metrics, unstable rankings).
- **FR-006**: A checker MUST reject an item lacking any required field, an evidence path that does not exist, a
  cited source id that is not in the research register, an unknown status, and a "fixed" item without a
  before/after record.
- **FR-007**: The tuning-set comparative benchmark and the no-human validity report MUST be regenerated after the
  fix, and their committed checks MUST pass on the regenerated reports.
- **FR-008**: The iteration record MUST store before (revision of the pre-fix reports) and after values for every
  run comparison (pairs, excluded, mean difference, r, p, Holm decision) and for failed-cell counts, and the
  checker MUST verify the "after" values against the committed reports.
- **FR-009**: The iteration report MUST state claims with their counterevidence, list defects reported but not
  fixed with the module that must change, and state that no holdout and no human data were used.
- **FR-010**: Historical fixtures (regression library, round-1 baseline, metric baseline, performance baseline)
  MUST remain unchanged, or any change MUST be versioned and explained.

### Key Entities

- **Backlog item**: one research hypothesis derived from recorded evidence, with its status and next experiment.
- **Evidence reference**: repository path plus a locator (JSON pointer, table row or test name).
- **Iteration record**: before/after measurements for one iteration, tied to the pre-fix revision.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the recorded MG-286/MG-287 findings appear as backlog items, each with counterevidence and a
  next experiment.
- **SC-002**: 0 tuning-set benchmark cells fail with a form-lookup error after the fix (36 before).
- **SC-003**: Every "after" number in the iteration record matches the committed reports (0 mismatches).
- **SC-004**: All five checker negative cases are rejected with a specific error.
- **SC-005**: 0 historical fixture hashes change without an explicit version note.

## Assumptions

- The two engineering defects are the only code fixes in scope; the chord-map defect needs `src/ai` (planner
  harmony) or `src/mgl` (migration) changes, which are off limits for this run, so it is reported, not fixed.
- "Source review" means re-checking the register entries the findings rely on; new sources are added only if
  verifiable, and the register check must keep passing.
- The pre-fix reports are identified by the git revision of the commit they were recorded in, so they stay
  reproducible without duplicating them in the tree.
- Tuning set only; the sealed holdout and human evidence remain untouched (owner-run).
- Non-goals: improving metric validity itself, new metrics, new arms, real-model runs, listener claims.
