# Feature Specification: MG-2715 Fixed-point stop, revision cap and fresh samples (extends MG-761)

**Feature Branch**: `feat/spec-ahead-3` (spec directory `2715-mg-2715-extends-mg-761-stop-rules-and-anytime-quality-curve-privacy`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2715 extends MG-761 (R8-442; R-IDEA-30343, R-IDEA-40821, R-IDEA-41024). AC-1: AC1/AC3
fixed-point detection; AC2 cap about three rounds (default 8) and moving remaining budget to fresh samples (residual after
MG-761) | AC-2: Curve checks and ledger evidence adjacent; evaluate complete per-rule prediction table separately
[covered] | AC-3: Three named outcomes must align with per-run iteration and summary; unrelated anytime curves do not prove
labels [covered]. Tests backlog.r8_442.ac01..ac03 [fail: planted: MG-761 behaviour reverted]."

**Extends**: MG-761 (pass). The autonomous repair loop stops at the first of eight named rules (satisfied, the four
budgets, patience, max_iterations, cancelled) and records one anytime point per iteration. It has no rule for a repair
that returns the song it was given (a fixed point), so such a run keeps repeating until patience or the cap, and any
remaining budget is left unspent instead of trying fresh starting songs. This feature adds that rule, an opt-in revision
cap of three rounds, and an opt-in "fresh samples" phase that spends the remaining evaluation budget on new offline
starting songs and keeps the best song of the whole run, never simply the last.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Is the fixed-point rule on by default? → A: No. It is enabled by the run's stop rules (`fixed_point: true`); the
  MG-761 default policy and the existing mock scripts are unchanged (FR-007, SC-004). The recommended experiment setting
  is fixed point on, revision cap 3, fresh samples on.
- Q: How are fresh-sample seeds chosen? → A: Deterministically, so a rerun with the same options gives the same samples
  (the seed rule itself was replaced in Session 2026-12-26).
- Q: When the best song is not the last one evaluated, what is staged on the draft? → A: Repair iterations stage as
  before; at the end, if the best song is not the draft head, it is staged once more as the final revision with a
  `select` step naming why (best objective); main is never touched.

### Session 2026-12-23

Answers are the independent reader's repair sentences (reader ae11, 2026-12-23), applied by the build agent.

- Q: Do the new anytime fields appear in a run with every new option off? → A: No. When a new option is on, every fresh
  sample has an anytime record (`phase: fresh`, seed, objective) and repair records carry `phase: repair`; with every new
  option off the records have no new field (FR-005).
- Q: How can the fresh phase end? → A: `budget_evaluations`, `satisfied`, `budget_seconds` or `cancelled` (FR-006).
- Q: Do the seconds budget and the person's cancel still hold during the fresh phase? → A: Yes: they are checked before
  each fresh sample and end the phase; the best song so far is kept (FR-003).
- Q: What does a fresh sample that cannot be made count as? → A: It is recorded with its reason and counts one
  evaluation; the phase goes on with the next seed (Edge Cases).
- Q: What scenario proves User Story 3? → A: Given a run that ends with `fixed_point+budget_evaluations`, when its
  outcome, last anytime record and summary are read, then all three name the same rules and iteration.

### Session 2026-12-26

Outside converge of 2026-12-25 found two gaps; answers are the recommended options, taken autonomously under the
owner's standing rule (decision 449) as reversible lead decisions, not owner approvals.

- Q: Which evaluated songs compete to be the song the run keeps? → A: Every song the run evaluated that it may keep:
  iteration 0, every repair candidate that passes the recheck (breaks no met check) and the recurrence guard, including
  one the selection refused as not better (the selection ranks by its own order, not by the MG-761 objective), and
  every fresh sample. The kept song is
  the best of these by the MG-761 objective (ties: earliest), and the fresh phase starts from it. A repair candidate the
  recheck or the recurrence guard refuses is never kept (MG-758's rule). This holds when any new option is on; with every
  new option off, MG-761's behaviour is unchanged (FR-007) (FR-004, SC-003).
- Q: Which seed does fresh sample k use? → A: The run seed plus the sample's iteration number (the last repair iteration
  plus k), so every evaluated song of the run has its own seed: iteration 0 uses the run seed, repair round i the run
  seed plus i, and no fresh seed equals a repair seed (FR-003).
- Q: What must hold when the fresh phase ends by the seconds budget or the person's cancel? → A: The phase ends before
  the next sample and names that end; the rule that the whole remaining evaluation budget is used applies only to the
  ends `budget_evaluations` and `satisfied` (SC-002, US2 scenario 3).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The loop stops at a fixed point (Priority: P1)

An experiment runner or agent runs the loop. When a repair iteration produces a song whose revision was already evaluated
in this run (the repair changed nothing, or returned to an earlier song), the loop stops with the named rule
`fixed_point` instead of repeating.

**Why this priority**: AC-1's fixed-point detection; repeating a fixed point wastes budget and hides convergence.

**Independent Test**: A mock script whose second repair returns the first repair's song stops at that iteration with
`fixed_point`; the anytime records and the run summary name the same rule and iteration.

**Acceptance Scenarios**:

1. **Given** a repair that returns an already evaluated revision, **When** rules are checked, **Then** the run stops
   with `fixed_point` at that iteration.
2. **Given** a run that keeps changing the song, **When** it runs, **Then** `fixed_point` never fires and the existing
   rules decide as before.

---

### User Story 2 - A three-round cap and fresh samples with the remaining budget (Priority: P1)

The runner chooses the cap of three revision rounds and turns on fresh samples. After the repair phase stops (fixed point,
cap, or patience) with evaluation budget left, the loop realises new offline starting songs from new seeds, evaluates
each, and stops when the budget is spent or a song satisfies every hard constraint. The song the run keeps is the best by
the MG-761 objective across all repair iterations and fresh samples; ties keep the earliest.

**Why this priority**: AC-1's cap and budget reallocation; keeping the last instead of the best loses quality.

**Independent Test**: A mock script whose round-2 song is better than round 3 keeps round 2; with fresh samples on and an
evaluation budget of 7, iteration 0 and three repair rounds use 4 evaluations, three fresh samples use the other 3, and a
fresh sample that is better is kept. A repair candidate that the selection refused as not better is kept at the end when it is
the best song of the run by the MG-761 objective.

**Acceptance Scenarios**:

1. **Given** `revision_cap` 3, **When** three repair rounds have run, **Then** the repair phase stops with rule
   `revision_cap`.
2. **Given** a later round worse than an earlier one, or a repair candidate refused by the selection that is better by the
   MG-761 objective than every other song the run may keep, **When** the run ends, **Then** the kept song is the best one.
3. **Given** fresh samples on and budget left, **When** the repair phase stops, **Then** fresh samples run until the
   budget is spent; each has an anytime record marked `phase: fresh`; the outcome names the repair stop rule and the
   fresh phase's end (`budget_evaluations`, `satisfied`, `budget_seconds` or `cancelled`).
4. **Given** fresh samples on after a repair phase of i rounds at run seed s, **When** the samples run, **Then** sample k
   uses seed s + i + k, and no fresh seed equals a repair seed (s + 1 .. s + i) or the run seed.

---

### User Story 3 - Outcomes align with records (Priority: P2)

The named outcome, the per-run iteration count and the summary agree, and anytime curves of other runs never prove a
run's label (AC-3, already covered; kept aligned for the new rules).

**Why this priority**: P2, because AC-3's alignment is already covered for the MG-761 rules; this story only keeps the
new rules in line, and a run with misaligned records can still be read from its steps.

**Independent Test**: For runs ending in `fixed_point`, `revision_cap` and a fresh-phase end, the outcome, the last
anytime record and the run summary name the same rule and iteration; a planted mismatch fails.

**Acceptance Scenarios**:

1. **Given** a run that ends with `fixed_point+budget_evaluations`, **When** its outcome, last anytime record and summary
   are read, **Then** all three name the same rules and iteration.

### Edge Cases

- Defaults unchanged: without `revision_cap` and fresh samples, existing runs, scripts and stored decision logs replay
  and give the same outcomes and steps; every new behaviour (fixed_point, revision_cap, fresh samples) is opt-in.
- Fresh samples use offline engines only; they never call a provider, even when the repair phase did.
- Evaluation budget unset: fresh samples cannot be on (refused as invalid options).
- A fresh sample equal to an evaluated revision counts against the budget and is recorded, not kept twice.
- A fresh sample that cannot be made is recorded with its reason and counts one evaluation; the phase goes on with the
  next seed.
- The seconds budget or the person's cancel during the fresh phase ends it before the next sample; the best song so far
  is kept.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A new opt-in stop rule `fixed_point` (enabled by the run's stop rules, off by default) MUST fire when an iteration's repaired song has a revision already evaluated
  in the run; it is checked after `budget_evaluations` and before `patience`.
- **FR-002**: An optional `revision_cap` (1..64 and not above `max_iterations`, else refused as invalid options; recommended 3) MUST stop the repair phase with rule `revision_cap`; when
  unset the existing `max_iterations` default (8) holds unchanged.
- **FR-003**: An optional fresh-samples phase (off by default; requires an evaluation budget) MUST, after the repair
  phase stops with `fixed_point`, `revision_cap` or `patience`, realise offline songs from deterministic new seeds (sample k
  uses the run seed plus its iteration number, the last repair iteration plus k, so no fresh seed equals a repair seed) until
  the budget is spent or a song satisfies every hard constraint. The seconds budget and cancel are checked before each
  fresh sample and end the phase; the best song so far is kept.
- **FR-004**: When any new option is on, the kept song MUST be the best by the MG-761 lexicographic objective (ties:
  earliest) over every evaluated song the run may keep: iteration 0, each repair candidate that passes the recheck and
  the recurrence guard (including one the MG-758 selection refused as not better) and each fresh sample. The
  fresh phase starts from that song. A candidate the recheck or the recurrence guard refuses is never kept. When the
  kept song is not the draft head at the end, it is staged once more as the final revision with a `select` step; main
  is never touched.
- **FR-011**: Every evaluated song counts one evaluation against the budget: iteration 0, each repair round and each fresh
  sample, including a fresh sample whose revision was already evaluated.
- **FR-005**: When a new option is on, every fresh sample MUST have an anytime record (`phase: fresh`, seed, objective)
  and repair records carry `phase: repair`; with every new option off the records have no new field.
- **FR-006**: The run outcome MUST name the repair stop rule, and when the fresh phase ran, its end rule, written
  `<repair rule>+<fresh end>` (for example `fixed_point+budget_evaluations`); the summary, the
  run's iteration count and the last anytime record MUST agree (AC-3). The fresh end is `budget_evaluations`,
  `satisfied`, `budget_seconds` or `cancelled`.
- **FR-007**: Defaults MUST keep existing runs, mock scripts and stored decision logs unchanged; stored projects replay
  unchanged.
- **FR-008**: Tests MUST use offline engines and mock providers only; no provider call or spend; mocks MUST NOT count as
  real models.
- **FR-009**: Tests `backlog.r8_442.ac01` (fixed point), `ac02` (cap, best kept, fresh samples) and `ac03` (outcome
  alignment) MUST fail when MG-761's behaviour is restored without this feature (planted).
- **FR-010**: No CHART, metric or metric-registry change (decision 325): the objective is MG-761's loop objective.

### Key Entities

- **Stop rule**: name, check position. New: `fixed_point`, `revision_cap`.
- **Anytime record**: adds `phase` (repair | fresh) and `seed` for fresh samples.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A scripted fixed point stops at its iteration in 100% of runs, with 0 further evaluations in the repair phase.
- **SC-002**: With fresh samples on and a fresh end of `budget_evaluations` or `satisfied`, 100% of the remaining
  evaluation budget is used or the run is satisfied; an end of `budget_seconds` or `cancelled` stops before the next
  sample and is named in the outcome.
- **SC-003**: With any new option on, the kept song's objective is never worse than any evaluated song the run may keep
  (FR-004), checked over all scripted runs, including one whose best song is a repair candidate the selection refused.
- **SC-005**: In 100% of runs with fresh samples, no two evaluated songs share a seed (iteration 0, repair rounds and
  fresh samples).
- **SC-004**: 0 changes in outcome or steps for the existing MG-761 mock scripts at defaults.

## Assumptions

- The AC-2 per-rule prediction table and curve/ledger adjacency are covered (eng-e1-remainder-receipts:100); this feature
  only keeps the new rules in that table.

## Notes

- Size: about 3 hours. Split if long: MG-2715a (fixed_point + revision_cap + best kept), MG-2715b (fresh samples phase).
