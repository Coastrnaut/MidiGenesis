# Feature Specification: Bench reports completion, edit latency and first playable output separately (AC-1)

**Feature Branch**: `feat/g-originality-perf`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1814 (CAP-0315; actor operator, artifact performance bench, "measure"; nearest MG-100, MG-802, MG-544,
MG-294). The ledger lists 7 ACs; this feature delivers AC-1 and proposes a split for the rest. AC-1: "On a large
real-size project the bench reports completion time, latency percentiles and time to first playable output as separate
numbers, each against a stated budget. Test backlog.cap_0315.ac01_edit_latency_three_numbers [fail: One combined number
is reported.]"

## Scope

In scope: AC-1 in the headless `studio bench run` (MG-719). Out of scope (proposed split): AC-2/3/5 input-to-presented
-frame latency, also during render and after zoom, apart from paint and audio latency, with drag delay spread (GUI,
needs the Qt studio); AC-4 round-trip loopback latency, jitter and device path (needs an audio or MIDI loopback device);
AC-6 render tail and render preemption as separate numbers (needs the render path); AC-7 edit and export latency per
fixture (bench fixtures list). Each is a separate id of under 3 h, or one GUI group for AC-2/3/5.

## Clarifications

### Session 2026-12-20

- Q: Does the block appear in the merged (invocation-level) summary? → A: No; it is per invocation only in this feature; merged summaries keep their current fields (FR-001).
- Q: Is the studio command's catalog output schema extended? → A: Not in this feature (that schema is open, so the field passes); the report schema file `resources/bench/bench-report.schema.json`, which is closed, gains the optional `edit_latency` property (FR-007).
- Q: Which note does one edit change? → A: Edit i sets the velocity of note (i mod notes) of the first track to 20 + (i mod 100), on one working copy of the project, then writes the SMF bytes (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The operator sees three separate numbers for a large project, each against its budget (Priority: P1)

The operator runs the bench. Besides the grid cells, the report has an `edit_latency` block for one large real-size
project (128 bars, 8 tracks, a synthetic song the bench builds itself). It gives three separate numbers: completion
time of processing the whole project, edit latency percentiles (one note edit to playable output), and time to first
playable output. Each number names its statistic, its stated budget and whether it is within it. No combined number is
given.

**Why this priority**: it is AC-1.

**Independent Test**: one smoke bench run; the report's `edit_latency` block has the project size, three entries with
their own values, statistic, budget and within flag, the edit entry has p50, p90, p95 and p99 and the number of edits,
and no field sums or combines them. Timings are never asserted.

**Acceptance Scenarios**:

1. **Given** a bench run, **When** the report is read, **Then** `edit_latency.project` names bars 128, tracks 8 and the
   note count.
2. **Given** the block, **When** it is read, **Then** `completion`, `edit` and `first_playable` each carry their timing,
   `statistic`, `budget_ms` and `within_budget` (true when the statistic is at most the budget).
3. **Given** the `edit` entry, **When** it is read, **Then** it reports p50, p90, p95 and p99 of the per-edit times and
   the number of edits measured.
4. **Given** the block, **When** it is read, **Then** it carries no combined or summed figure, and its rule says the
   three numbers are reported separately.
5. **Given** a failing step, **When** the bench runs, **Then** the entry has ok false with its error and the outcome is
   stage_failed (as for grid stages).

### Edge Cases

- A non-Release build: the block is still written; the report's existing comparable flag and warning apply.
- Budgets are stated engineering targets, uncalibrated; within_budget is a reading, never a pass or fail of the run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every bench report MUST carry `edit_latency` for the fixed large project (128 bars x 8 tracks, the bench's
  own synthetic MGL song).
- **FR-002**: `completion` MUST time compiling the project, analyze-all and both exports (median and p95 over the run's
  iterations, after its warm-ups), statistic median_ms, budget 20000 ms.
- **FR-003**: `edit` MUST time single note edits, each from changing one note to having playable SMF bytes, 20 edits per
  iteration, and report p50, p90, p95 and p99 (nearest rank) over all measured edits, statistic p95_ms, budget 250 ms.
- **FR-004**: `first_playable` MUST time MGL text to the first SMF bytes (compile plus SMF export), statistic median_ms,
  budget 5000 ms.
- **FR-005**: Each entry MUST carry `what`, `statistic`, `budget_ms`, `within_budget`; the block MUST carry a rule stating
  the numbers are separate and a budget note stating the budgets are uncalibrated targets; no combined figure.
- **FR-006**: A failed entry MUST be listed in failed_stages as `edit_latency/<entry>` and set the outcome stage_failed.
- **FR-008**: A `large_only` boolean parameter (default false) MUST skip the grid cells and engine timings (empty
  arrays) so the edit latency block can be measured on its own.
- **FR-007**: The report schema file MUST describe the block (optional field, so earlier reports stay valid); the bench
  stays offline and Qt-free.

### Key Entities

- **Edit latency block**: project, completion, edit, first_playable, rule, budget_note.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A smoke bench run gives 3 separate entries, each with its own budget, in 100% of runs.
- **SC-002**: 0 combined figures in the block.
- **SC-003**: The test asserts structure and recorded fields only, never machine timing, and runs under 60 s (it runs
  the bench with a `large_only` parameter that skips the grid cells and engines, 0 warm-ups and 2 iterations).

## Assumptions

- "Large real-size project" is a 128-bar, 8-track song (about 4 minutes at 120 qpm), built by the bench, not a user file.
- Budgets: completion 20 s, edit p95 250 ms, first playable 5 s, stated here and in the report.
