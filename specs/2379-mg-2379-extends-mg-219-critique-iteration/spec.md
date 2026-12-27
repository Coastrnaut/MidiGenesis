# Feature Specification: MG-2379 critique iteration policies (collateral bound, new findings, obligations, Pareto, minimal candidate)

**Feature**: `2379-mg-2379-extends-mg-219-critique-iteration` · **Created**: 2026-12-22 · **Status**: Draft
**Input**: ledger MG-2379 (rule-8 addition to the passed MG-219, source R8-106): AC-1 bound collateral diff and persist/
reopen the minimal candidate; AC-2 explicit planted new finding and severity policy; AC-3 explicit complete
prior-obligation set and decisions independent of model text; AC-4 critique as MGL changes across other surfaces
(proposed split, not built here); AC-5 a Pareto check of the patched candidate. Tests backlog.r8_106.ac01, ac02, ac03,
ac05.

## Clarifications

### Session 2026-12-22

- Q: In which order are the rejection reasons applied when several hold? → A: The patch-apply failure, then the MG-674
  brief re-check, then the collateral bound, then a new finding, then a prior obligation, then the MG-219 load and margin
  rule; the first reason that holds is recorded.
- Q: Which notes count as inside the finding when the finding names no track (a bar finding over all tracks)? → A: Every
  track's notes whose start lies in the finding's bars count as inside; for a track finding only that track's notes in
  those bars count.
- Q: Are the new policy fields written into the result JSON when the policies are off? → A: No; the round fields
  (`collateral`, `new_findings`, `pareto_non_dominated`, `pareto_compared`) and the result field `obligations` appear only
  when their policy is on, so default JSON is byte-identical.
- Q: Which objectives does the Pareto check compare? → A: Only the objective names both candidates carry, using the
  values after the patch; lower is better; a candidate dominates another when it is no worse on every common objective and
  better on at least one.
- Q: When does a finding count as present after a round for obligations and new findings? → A: When the after report
  holds a finding with the same metric, track, first bar and bar count; severity is not compared for obligations.

### Session 2026-12-23

Answers are the independent reader's repair sentences (reader ae11, 2026-12-23).

- Q: How is FR-007 stated without prescribing the code? → A: A planted before and after report can be decided without running a loop, with the same policies and obligations, and gives the same decision and reason as the loop.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A round may not rewrite music far from its finding, and the smallest good result can be kept (Priority: P1)

As a composer running the critique loop, I want a round rejected when its patch changes more than a set number of notes
outside the finding's bars and track, and I want the earliest accepted round that already reaches the final finding load
saved and reopened exactly, so I keep the smallest change that does the job (backlog.r8_106.ac01).

**Independent Test**: run the loop on the MG-219 fixture with a collateral bound of 0; every accepted round has 0
collateral notes and a rejected round with collateral says so; the minimal candidate round's proposal, saved as a
transaction document and loaded back, applied to the original song gives the recorded revision of that round.

**Acceptance Scenarios**:

1. **Given** a collateral bound B, **When** a round's patch changes more than B notes outside the finding's bars or on
   another track, **Then** the round is rejected with the reason `collateral N notes outside the finding > bound B` and
   rolled back.
2. **Given** a finished loop with accepted rounds, **When** the minimal candidate is asked for, **Then** it is the earliest
   accepted round whose finding load after the round equals the final load (to 6 decimals).
3. **Given** the minimal candidate's proposal, **When** its transaction is saved as a document and loaded back, **Then**
   applying it to the base song reproduces the round's recorded revision.
4. **Given** a loop with no accepted round, **When** the minimal candidate is asked for, **Then** none is given.

### User Story 2 - A round that adds a serious new finding is rejected (Priority: P1)

As a composer, I want a round that creates a new finding at or above a stated severity rejected even if the total load
drops, so a fix in one place is not paid for by a new fault in another (backlog.r8_106.ac02).

**Independent Test**: the round decision applied to a planted before/after pair whose after report adds a finding of
severity 0.9 is rejected with `new finding`; with the policy off, or the new finding below the severity, the decision is
the MG-219 decision.

**Acceptance Scenarios**:

1. **Given** the new-finding policy with severity S and an after report holding a finding (metric, track, bars) absent
   before with severity >= S, **When** the round is decided, **Then** it is rejected and the reason names the finding.
2. **Given** the same pair with the new finding's severity below S, **When** decided, **Then** the MG-219 rule decides.
3. **Given** the policy off, **When** decided, **Then** the decision equals MG-219's.

### User Story 3 - Resolved findings stay resolved, whatever the model says (Priority: P1)

As a composer, I want every finding resolved by an accepted round kept as an obligation that later rounds may not bring
back, the complete obligation set reported, and decisions that never depend on the critic's model commentary
(backlog.r8_106.ac03).

**Independent Test**: a planted later round that brings back a finding resolved earlier is rejected with `breaks prior
obligation`; the loop result lists the obligation set; two fake providers with different commentary give the same round
decisions, reasons and obligations.

**Acceptance Scenarios**:

1. **Given** the obligation policy and an accepted round that resolved findings F, **When** a later round's after report
   holds any finding of F, **Then** the round is rejected and the reason names it.
2. **Given** a finished loop with the policy, **When** the result is read, **Then** `obligations` lists every finding
   resolved by an accepted round, in round order, each with the round that resolved it.
3. **Given** two fake providers returning different commentary text, **When** the loop runs with each, **Then** the rounds'
   accepted flags, reasons, obligations and final revision are identical.

### User Story 4 - The chosen candidate is checked against the others (Priority: P2)

As a researcher, I want each round to record whether the revision candidate it used is non-dominated on its objectives
among the round's candidates, so a claim that the patch was a best trade-off can be checked (backlog.r8_106.ac05).

**Independent Test**: the Pareto check on planted candidate objective sets: a candidate worse on every objective than
another is dominated; the loop with the Pareto record on gives each round a `pareto_non_dominated` flag and the number of
candidates compared.

**Acceptance Scenarios**:

1. **Given** candidates A {x: 0.2, y: 0.3} and B {x: 0.1, y: 0.2} where lower is better, **When** checked, **Then** A is
   dominated by B and B is non-dominated.
2. **Given** the Pareto record on, **When** the loop runs, **Then** each round with candidates records the flag and the
   count; with the record off the round JSON is unchanged.

### Edge Cases

- A round whose patch cannot be applied keeps the MG-219 reason; policies are not checked.
- Collateral counts notes added, removed or modified (by note id) outside the finding's bars (start tick outside the
  window) or on another track.
- A finding is identified by its metric, track, first bar and bar count; severity is the critic's flag confidence (0..1).
- Candidates with no common objective are not comparable: the chosen candidate is then non-dominated.
- With every policy off (the defaults), results and their JSON are byte-identical to MG-219.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An opt-in collateral bound (off by default) rejects a round whose patch changes more notes outside the
  finding's bars and track than the bound; each round records its collateral count while the bound is on.
- **FR-002**: The minimal candidate of a result is the earliest accepted round whose after-load equals the final load to 6
  decimals; its proposal's transaction survives a save and load as a transaction document and reproduces the round's
  revision on the base song.
- **FR-003**: An opt-in new-finding policy with a severity threshold (0..1) rejects a round whose after report holds a
  finding absent before with severity at or above the threshold; the reason names the finding.
- **FR-004**: An opt-in obligation policy keeps every finding resolved by an accepted round; a later round whose after
  report holds one of them is rejected; the result lists the obligations (finding and resolving round).
- **FR-005**: The round decision reads only measured reports and objectives, never provider commentary; the same song,
  options and seed with different commentary give identical decisions.
- **FR-006**: An opt-in Pareto record gives each round `pareto_non_dominated` (the used candidate is not dominated on its
  common objectives, lower is better, by any other candidate of the round) and `pareto_compared` (number of candidates).
- **FR-007**: A planted before and after report can be decided without running a loop, with the same policies and
  obligations, and gives the same decision and reason as the loop.
- **FR-009**: Rejection reasons apply in the order: patch not applied, brief re-check, collateral bound, new finding,
  prior obligation, MG-219 load and margin rule; policy fields appear in JSON only when their policy is on.
- **FR-008**: Defaults keep MG-219 behaviour and its JSON byte-identical; options are validated (bound -1 = off or 0..10000,
  severity -1 = off or 0..1; obligations and Pareto record off by default); offline; Qt-free; deterministic; no metric, generated note or stored request changes.

### Key Entities

- **Round policies**: collateral bound, new-finding severity, obligations on, Pareto record on.
- **Obligation**: finding key (metric, track, bar, bars) and the round that resolved it.
- **Minimal candidate**: round index and its proposal transaction.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: backlog.r8_106.ac01, ac02, ac03 and ac05 pass in the targeted run and the batch gate; test_orch_iteration
  still passes unchanged.
- **SC-002**: Planted faults caught: each policy disabled inside the decision (the MG-219 behaviour) fails its ac test.
- **SC-003**: 0 USD, no network; MG-219 JSON with defaults unchanged (backlog.r8_106.ac05 checks that no policy key appears with every policy off).

## Assumptions

- AC-4 (critique as MGL changes quoting tool facts in `midigenesis_ws compose --rounds`, MCP `song.compose_draft` and the
  evolve tools) is a proposed split: it spans CLI, MCP and evolve surfaces owned by other features.
- "Lower is better" holds for the revision specialist's objectives (they are deviations on a common scale).
