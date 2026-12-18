# Feature Specification: Supplied comparison protocol (MG-3625, F18)

**Feature Branch**: `speckit/f-scoring` (implemented on main in 4a0ba60c0)

**Created**: 2026-12-17

**Status**: Implemented (gated green in batch gate 20261217T051341Z, source 4e3baefae); specification written after the fact

**Input**: User description: "MG-3625 (F18) Supplied comparison protocol, implemented in 4a0ba60c0 and gated (20261217T051341Z). Protocol for supplied comparisons keeping the mg.experiment/1 schema; existing plans still run; refusals cover a source mismatch and a lost metric."

## Context

An experiment plan (`mg.experiment/1`) supplies choices (edit bundles) to compare against one parent song, in up to
three rounds, where later choices may depend on what earlier choices showed (`when` conditions). The run writes an
`mg.experiment.result/1` report with a ranking and a strict shortlist. F18 (takeover plan section "F18 · Supplied
comparison protocol" in the private planning file `MidiGenesis-tmp/f01/takeover.md`, cited by path only) tightens how
supplied comparisons are decided: a missing proof must never silently remove an obligation, declared linked groups are
judged as a whole, and a "10A" final pair needs two separate passing records (against its step parent and against the
original) instead of summing deltas. Predecessors: MG-3620 (F13) and MG-3623 (F16). Both schemas keep every existing field.

## Clarifications

### Session 2026-12-17

Questions resolved autonomously with documented defaults that follow the built code (owner standing rule: no blocking questions).

- Q: Does a required group member that was skipped by a verified false condition keep the group open? → A: No. A skipped required member is closed (its condition was verified); only pending, failed, invalid or alias-pending members stay open.
- Q: Does a failed 10A link remove the row from the ranking or only from the shortlist? → A: Only from the shortlist; the row stays in the ranking and its `ten_a` record shows why it is not selectable.
- Q: Is an unresolved choice ever retried automatically in a later round? → A: No. It stays pending with its reason and is listed in `outstanding`; a later run with new evidence decides it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Existing plans keep running (Priority: P1)

An experimenter runs a plan written before F18 (no `groups`, no new keys). It is accepted and decided exactly as
before; the result keeps every field it had and only gains new fields.

**Why this priority**: Ledger acceptance: existing mg.experiment/1 plans still run.

**Independent Test**: The contract test expands an existing-shape plan (four morph batches, 200 rows) and checks the
strict eligibility edge (0.90 refused, 0.90 + 1e-12 accepted), unchanged from before.

**Acceptance Scenarios**:

1. **Given** an mg.experiment/1 plan without `groups`, **When** it is validated and expanded, **Then** it is accepted
   and produces the same rows as before (200 rows, last id `D-50`).
2. **Given** a plan with an unknown top-level key, **When** it is validated, **Then** it is refused with "expected mg.experiment/1".

---

### User Story 2 - A missing proof never removes an obligation (Priority: P1)

A later choice depends on an earlier one. If the earlier choice was verified and the condition holds, the later choice
runs. If it was verified and the condition is false, the later choice is skipped with the reason. If the earlier
choice is pending, failed or invalid, the condition is unknown: the later choice stays unresolved (not skipped) and is
listed as outstanding. A diagnostic control that stays unresolved blocks any recommendation.

**Why this priority**: The takeover analysis found that an unfinished prior could turn into a silent skip.

**Independent Test**: Conditions on completed, invalid, pending, skipped and aliased priors give run / unresolved /
unresolved / skipped / run respectively.

**Acceptance Scenarios**:

1. **Given** a condition on an invalid prior, **When** conditions are evaluated, **Then** the result is unresolved
   ("B is invalid"), never a skip.
2. **Given** a condition on a pending prior, **When** evaluated, **Then** it is unresolved ("C is pending").
3. **Given** a condition on an alias of a completed choice, **When** evaluated, **Then** the alias's owner is consulted.
4. **Given** a control left pending at the end of the rounds, **When** the run decides, **Then** it stops with
   "required control unresolved" and makes no recommendation; an invalid control stops with "invalid required control".

---

### User Story 3 - Declared linked groups are judged as a whole (Priority: P2)

A plan may declare linked groups: a primary (the combined choice) and its member arms, some of them required. The
primary is tested intact whatever its arms do. A group whose required arm is still open is unqualified and its primary
cannot be shortlisted. An open optional arm keeps the primary's result and marks the attribution "unknown".

**Why this priority**: Replays such as 124's linked choices need the joint result, not a sum of single arms.

**Independent Test**: A group whose required arm lost and optional arm failed is qualified with attribution
"unknown"; a group whose required arm is pending is unqualified with attribution "unresolved".

**Acceptance Scenarios**:

1. **Given** a group whose primary completed, required arm completed (even with a loss) and optional arm failed,
   **When** groups are judged, **Then** the group is qualified and attribution is "unknown".
2. **Given** a group whose required arm is pending, **When** judged, **Then** it is unqualified, lists the arm as
   unresolved required, and attribution is "unresolved"; its primary is removed from the shortlist.
3. **Given** a malformed group (primary not a supplied choice, primary among its members, required not a subset of
   members, unknown key, duplicate id, more than 64 groups), **When** the plan is validated, **Then** it is refused.

---

### User Story 4 - A final pair needs two separate passing records (10A) (Priority: P2)

When the plan binds an `original`, each eligible row carries two records of its exact final pair (source and MIDI
hash): one against its own parent (the step) and one against the original. Each record is strict on its own: CHART
strictly above 0.90, both deltas strictly above the floor, same known terms and same lead, comparable and the hard gate
passed. Only a row whose two records both pass and name the same final pair stays selectable. Deltas are never added
across steps.

**Why this priority**: Prevents crediting a final that beats only the original while losing against its step.

**Independent Test**: With O = (0.890, 0.840) and step S = (0.899, 0.845), final F = (0.901, 0.843) fails (loses MIDI
against S) while F = (0.901, 0.846) passes.

**Acceptance Scenarios**:

1. **Given** F = (0.901, 0.843), **When** the two records are linked, **Then** the link fails "against parent".
2. **Given** F = (0.901, 0.846), **When** linked, **Then** it passes.
3. **Given** two records naming different final pairs, **When** linked, **Then** it fails.
4. **Given** a mismatched lead track, or CHART exactly 0.90, **When** a record is made, **Then** it is not strict.

---

### User Story 5 - Refusals for a source mismatch and a lost metric (Priority: P1)

A comparison is refused when the supplied source does not match its pinned hash ("missing, stale or oversized
input"), and a row that lost a known metric is never eligible even when coverage and both scores improved.

**Why this priority**: Ledger acceptance: refusals cover a source mismatch and a lost metric.

**Independent Test**: A file whose hash differs from its binding is refused as stale; a row with a lost
`melody.leap_recovery` and scores 0.95/0.95 against 0.70/0.70 is not eligible.

**Acceptance Scenarios**:

1. **Given** a binding whose sha256 does not match the file, **When** bound, **Then** it is refused with a message containing "stale".
2. **Given** a row with a lost known metric, **When** eligibility is decided, **Then** it is not eligible.

### Edge Cases

- A condition on a skipped prior is a verified false condition (skip), not unknown.
- A losing arm never vetoes its group's primary.
- Two records with equal hashes but one failing is still a failed link.
- Identical choices share one proof through aliases; each keeps its own id.
- The plan-level `minimum_gain` (default 1e-9, below 1) is the floor of both records.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan schema MUST remain `mg.experiment/1` and the result `mg.experiment.result/1`; every existing
  field MUST keep its meaning; new keys are optional (`groups` in the plan; `groups`, `outstanding`, per-row `ten_a` in the result).
- **FR-002**: A plan with any top-level key outside the allowed set MUST be refused.
- **FR-003**: For each `when` condition, a prior in state pending, failed or invalid MUST make the later choice
  unresolved (kept pending with reason "unresolved: ..."); a verified prior lacking the predicate MUST skip the later
  choice with the reason; aliases MUST be resolved to their owner first.
- **FR-004**: Every choice still pending when the rounds end MUST be listed in `outstanding` and MUST NOT be retried automatically within the run.
- **FR-005**: A pending control MUST stop the run with "required control unresolved" and an invalid control with
  "invalid required control", with no recommendation.
- **FR-006**: `groups` MUST be a list of at most 64 objects with only `id`, `primary`, `members`, `required`; ids
  unique; primary and members MUST be supplied choices; the primary MUST NOT be a member; required MUST be a subset of members.
- **FR-007**: Each group result MUST record the primary's state, strictness and delta, every member's state and delta,
  `qualified` (primary completed and no required member open), `unresolved_required`, and `attribution`
  ("complete" when nothing is open, "unknown" when only optional members are open, "unresolved" when a required member is open).
  A member counts as open unless completed (required members also close when skipped).
- **FR-008**: The primary of an unqualified group MUST be removed from the shortlist.
- **FR-009**: With `original` bound, each eligible row MUST carry `ten_a` with two records (against the step parent and
  against the original), each naming the final source and MIDI hashes, the deltas, the term and lead checks and
  `strict`; the link passes only when both are strict and both name the same final pair; the row's `useful` flag is
  ANDed with the link result, so only passing rows reach the shortlist; failing rows stay in the ranking.
- **FR-010**: A record MUST be strict only if CHART > 0.90 (equality fails), both deltas > floor, same known terms,
  same lead, comparable and hard gate passed; against the step it also requires the row's own strict status. Deltas MUST NOT be summed across steps.
- **FR-011**: A supplied input whose sha256 does not match MUST be refused with a "missing, stale or oversized input" message.
- **FR-012**: A row with a lost or gained known metric MUST NOT be eligible.
- **FR-013**: The protocol MUST run offline on local files only and MUST NOT adopt any result automatically.

### Key Entities

- **Plan** (`mg.experiment/1`): question, reference, choices (id, bundle, round, when, control), optional original, minimum_gain, groups.
- **Group**: id, primary, members, required.
- **Group result**: id, primary, state, strict, delta, members, qualified, unresolved_required, attribution.
- **10A link** (`ten_a`): records [vs step, vs original], reasons, pass.
- **Record**: parent, final {source_sha256, midi_sha256}, delta {chart, midi}, checks {terms, lead}, strict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of pre-F18 plan shapes in the contract test are accepted and expand to the same rows.
- **SC-002**: 0 conditions on pending, failed or invalid priors become skips in the contract test.
- **SC-003**: The two 10A synthetic finals give fail and pass exactly as stated; equality at 0.90 fails.
- **SC-004**: The source-mismatch and lost-metric refusals both occur in the contract test.
- **SC-005**: `core.experiment_contract` passes in the Release suite and the product gate.

## Assumptions

- The private replays (124 linked choices, 006 ties, roles-124) stay in the private `exercise()` path and are not part
  of CTest; CTest uses synthetic rows only.
- "Existing plans still run" is shown by schema acceptance and expansion of existing shapes in CTest, plus the private replays.
- Scoring itself (F15) and explanations (F16) are reused unchanged.
