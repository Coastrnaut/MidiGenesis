# Feature Specification: Immutable cold and cached run receipts

**Feature Branch**: `feat/mg-3650-run-receipts`
**Created**: 2026-12-18
**Status**: Draft
**Input**: ledger MG-3650, from owner decision 193 (2026-12-17, eng-r7 assessment p3). Its predecessor MG-3647 (coverage
receipts) is on proto/1217.

## Background

Two things went wrong with a speed figure, and both were silent:

- A run measured a 41.14% speed-up on a cold start. A later run in the same workspace reused the stored comparisons
  (a warm run) and rewrote the same report, so the cold figure was lost.
- The CPU time was read from the job the runner was started in, so it counted unrelated processes.

The experiment runner now measures CPU in its own job object, but that is not enough on its own:

- a run leaves no lasting record of whether it was cold or warm;
- a rerun replaces the earlier report;
- nothing stops a speed claim from resting on warm runs or on a single run.

## Clarifications

### Session 2026-12-18

Autonomous run. Each answer is the recommended default, recorded as a reversible lead-side decision.

- Q: Which runs write a receipt?
  → A: Every experiment runner run that finishes or stops: complete, budget, pressure, QUIET, cancel and ceiling stops.
  Also every Morph command-line run that returns a result. A run that crashes writes none, and its absence is visible
  because the numbering has no entry for it.
- Q: Where do the receipts go?
  → A: For the experiment runner, the workspace's `receipts/` folder, next to `result.json`. For Morph, the folder
  given by a new receipts option, or `receipts/` inside the history folder when one is used. The full receipt is also
  printed in Morph's output.
- Q: What makes a run cold, warm or mixed?
  → A: The comparisons reused from earlier runs (stored measurements or stored comparison records) against the ones
  computed in this run. No reuse means cold. Reuse with nothing computed means warm. Reuse with some computed means
  mixed. Duplicates removed inside one run do not count as reuse.
- Q: Which CPU figure is accepted?
  → A: Only CPU time from the run's own scope: its own job object on Windows, or its own process and waited-for
  children elsewhere. Any other scope records the CPU time as missing, with the scope named. It is never recorded as a
  number.
- Q: How are the speed arms paired?
  → A: Exactly two arms, with the same number of runs, at least 3 each. Ordered by start time, the runs must alternate
  between the arms, and pair i is the i-th run of each arm. Every run must be cold, with own-scope CPU and an intact
  receipt. Within an arm, the binary and script hashes must agree.
- Q: Does `result.json` still change from run to run?
  → A: Yes. `result.json` stays the live view of the latest run, so existing readers keep working. The record is the
  numbered report copy, written once when each run finishes, plus its receipt. A rerun adds new numbers and never
  replaces an earlier one.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every run leaves a receipt nobody can overwrite (Priority: P1)

An engineer runs an experiment, then reruns it in the same workspace. The first run leaves receipt 1 (cold) and its
report copy 1. The rerun leaves receipt 2 (warm, with its reuse count) and report copy 2. Receipt 1 and report copy 1
are byte-identical to before the rerun.

**Acceptance Scenarios**:

1. **Given** a fresh workspace, **When** a run finishes, **Then** `receipts/run-0001.json` exists. It records: cache
   state cold with reuse and computed counts, wall seconds, CPU seconds with its scope, worker count, binary hashes,
   script hashes, the inputs, and the numbered report copy with its hash.
2. **Given** that workspace, **When** the same plan runs again, **Then** `run-0002.json` records warm (or mixed) with
   its counts, and the earlier receipt and report copy are unchanged.
3. **Given** an existing receipt file name, **When** a write targets it, **Then** the write is refused and the next
   free number is used.

### User Story 2 - Speed claims only from paired cold runs (Priority: P1)

**Acceptance Scenarios**:

1. **Given** 3 cold receipts per arm in alternating order, **When** the speed comparison runs, **Then** it prints the 3
   pairs and the median wall and CPU ratios.
2. **Given** a warm or mixed receipt among them, **When** it runs, **Then** it refuses with `speed.not_cold`, naming
   the file.
3. **Given** fewer than 3 runs in an arm, or unequal counts, **When** it runs, **Then** it refuses with
   `speed.too_few` or `speed.unpaired`.
4. **Given** two runs of one arm next to each other in start order, **When** it runs, **Then** it refuses with
   `speed.not_alternating`.
5. **Given** a receipt whose CPU time is missing because of its scope, **When** it runs, **Then** it refuses with
   `speed.cpu_scope`.
6. **Given** a receipt edited after writing, or one whose arm's hashes differ, **When** it runs, **Then** it refuses
   with `speed.damaged` or `speed.arm_mixed`.

### Edge Cases

- **A stopped run** (budget, pressure, QUIET, cancel): still writes its receipt and report copy, with its stop reason.
- **A Morph run with no history folder and no receipts option**: the receipt appears only in the output. Morph without
  stored measurements is always cold.
- **Two runs writing at the same moment**: each takes a different number, because a write never replaces a file.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every finished or stopped experiment run and every Morph command-line run MUST produce a receipt
  (`mg.run.receipt/1`) with these fields:
  - kind and start time;
  - wall seconds;
  - CPU seconds and their scope, with a flag saying whether that scope is the run's own;
  - worker count;
  - the cache state (cold, warm or mixed) with reused and computed counts;
  - binary hashes and script hashes;
  - the inputs;
  - the report copy and its hash, where one exists;
  - a hash over the whole receipt.
- **FR-002**: Receipts and report copies MUST be written once, under numbered names (`run-NNNN.json`,
  `result-NNNN.json`). An existing file is never replaced; the next number is taken. `result.json` remains the live view of the latest run.
- **FR-003**: A CPU figure from any scope other than the run's own MUST be recorded as missing, with the scope named.
- **FR-004**: The speed comparison command MUST:
  - pair at least 3 cold runs per arm in alternating start order;
  - refuse otherwise, with the named codes of User Story 2;
  - print the pairs and the median ratios;
  - exit 2 when it refuses.
- **FR-005**: Receipts MUST NOT change any score, ranking, verdict, acceptance, coverage receipt or exit code. Existing
  outputs keep their content. The only changes are added fields that point to the receipt.
- **FR-006**: The tests MUST plant a warm rerun and a CPU scope error, and show the speed comparison refusing both.
  They use dev or synthetic fixtures only.

### Key Entities

- **Run receipt**: one per run; immutable; numbered.
- **Report copy**: the finished run's report, kept under its own number.
- **Speed comparison**: the two arms, the pairs, and the medians or a refusal.

## Success Criteria *(mandatory)*

- **SC-001**: After a run and a rerun in one workspace, there are 2 receipts and 2 report copies. Receipt 1 says cold
  and receipt 2 says warm or mixed, and receipt 1 is byte-identical before and after the rerun.
- **SC-002**: A speed comparison over 3+3 alternating cold receipts succeeds. Each of the planted cases (warm, too few,
  unpaired, not alternating, CPU scope, damaged, mixed arm) is refused with its code.
- **SC-003**: Every score, verdict and coverage figure of the existing experiment and Morph tests is unchanged, and
  those tests pass.

## Assumptions

- The CPU measurement in the run's own job object (from the runner fixes) is reused; this feature does not build a
  second one.
- The experiment's cross-run reuse is the stored comparison record of each choice. Morph's is the stored measurement
  history and resumed checkpoint rows.
- No real songs are used, and no Music-lane number moves.
