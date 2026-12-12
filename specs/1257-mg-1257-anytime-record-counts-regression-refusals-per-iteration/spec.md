# Feature Specification: Anytime record counts regression refusals per iteration

**Feature Branch**: `feat/mg-1230-1257-ranking-auto`
**Created**: 2026-12-12
**Status**: Draft
**Input**: User description: "MG-1257: The anytime record counts per iteration the candidates refused for regressing a previously satisfied constraint. Source group PG-33 (product, autonomy loop); source key G-11. Nearest: MG-761, MG-758 (pass)."

## Clarifications

### Session 2026-12-12

Autonomous run: each question resolved with the recommended default as a reversible lead decision.

- Q: Is a candidate that breaks several satisfied constraints counted once or once per constraint? → A: Once per refused candidate (one re-check step); the broken constraint ids stay in that step's reason.
- Q: Where else does the count appear besides `studio auto curve`? → A: In the run's anytime records (the library run result) and the run-end summary curve of the decision log, which `studio auto curve` reads; no other command changes.
- Q: Is the count cumulative over the run? → A: No, per iteration; a reader sums the points for a run total.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The curve shows how many repairs were refused for regressing (Priority: P1)

A person (or an agent through the studio CLI) reads the anytime-quality curve of an autonomous run (`studio auto curve`).
Today a flat curve does not say whether the loop found nothing or refused repairs that broke a constraint the song
already met (the MG-758 re-check, code `orch.recheck.broken`). Each curve point now carries `regressions_refused`: how
many candidates of that iteration the re-check refused for regressing a previously satisfied constraint.

**Why this priority**: it is the whole feature; it makes a flat curve explainable.

**Independent Test**: `core.r8_auto_regressions_refused` and `cli.r8_auto_regressions_refused`.

**Acceptance Scenarios**:

1. **Given** the mock provider script whose repair breaks the plan's tempo (a satisfied brief constraint), **When** the
   loop runs two iterations, **Then** the anytime record of each iteration with a re-check refusal has
   `regressions_refused` equal to the number of `recheck` steps of that iteration with code `orch.recheck.broken`
   (1 each), and iteration 0 has 0 (`core.r8_auto_regressions_refused`).
2. **Given** that run, **When** the person runs `studio auto curve --run N --json`, **Then** every point has an integer
   `regressions_refused`, and the point of an iteration where a regressing repair was refused shows 1
   (`cli.r8_auto_regressions_refused`). Planted failure: a curve whose points lack the key (the MG-761 curve) fails the
   check; the check evaluates its "count present and equal to the refusals" assertion on a copy of the points with the
   key removed and requires it to be false.
3. **Given** the mock script whose repair regresses the score without breaking a satisfied constraint (refused by
   selection, `not_better`), **When** the loop runs, **Then** every point has `regressions_refused` 0 (a refusal by
   selection is not a regression refusal) (`core.r8_auto_regressions_refused`).

### Edge Cases

- A candidate refused by the recurrence guard (`orch.loop.recurrence`) is not counted.
- An iteration that stops before a re-check (budget, patience, satisfied) records 0.
- The count is per iteration, not cumulative.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each anytime record MUST carry `regressions_refused`: the number of re-check steps of its iteration whose
  code is `orch.recheck.broken` (one per refused candidate, however many constraints it broke).
- **FR-002**: Iteration 0 MUST record 0.
- **FR-003**: `studio auto curve` points and the run-end summary curve MUST include `regressions_refused` (integer >= 0).
- **FR-004**: Refusals for other reasons (recurrence guard, not better in selection) MUST NOT be counted.
- **FR-005**: The loop's behaviour (selection, staging, stop) MUST be unchanged; only the record gains a field.

### Key Entities

- **Anytime record**: one point of the anytime-quality curve per iteration (MG-761), now with `regressions_refused`.

## Success Criteria *(mandatory)*

- **SC-001**: On the planted regressing-repair run, 100% of iterations with a regression refusal show the count 1 on the curve.
- **SC-002**: On the not-better run, every point shows 0.
- **SC-003**: Existing MG-761/767 curve checks still pass.

## Assumptions

- The MG-758 re-check and its code `orch.recheck.broken` are unchanged; one candidate per iteration today, so a count
  above 1 needs a future multi-candidate pool and is already supported by counting steps.
- Offline and mock only; no provider contact; 0 USD.
