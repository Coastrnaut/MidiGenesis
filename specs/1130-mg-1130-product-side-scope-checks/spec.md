# Feature Specification: Product-side scope checks (MG-1045 amendment, S11-8)

**Feature Branch**: `feat/g-scope-checks` (spec folder `specs/1130-mg-1130-product-side-scope-checks`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-1130: the product computes `N_base`, `N_scope` and every scope-check verdict (the closed
list after the owner's S-12 decision: GM program, key via the independent theory method of MG-1049, and the others of
MG-1102 FR-008) on the output's scope-track tuples found by track name; `kit check` stops taking them as inputs (S11-8,
left out of MG-1045 by its spec). Acceptance: the product-side `N_base`, `N_scope`, `E_max` and scope-check verdicts
equal MG-1102's oracle on every product-leg case (0 divergences), with planted failing scope checks detected; MG-1102's
'Not compared' list loses those fields; no study claim cites S11-8 before this passes." Research positions a6
(rulings-2026-12-10.md section 23), started under owner decision 323.

## Clarifications

### Session 2026-12-21

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, a reversible lead decision.

- Q: In what form does the result report the verdicts? → A: `scope_checks` stays a list, now `{id, kind, pass}` per
  check (computed, so the 0 USD controls compare keeps reading `pass`), plus a `checks` object `{id: "pass"|"fail"}` in
  the oracle's naming so the product leg compares it id by id.
- Q: Where does the key check's target come from in the oracle comparison, since the oracle's key check has no target?
  → A: From the case's research golden (`expect.key`, tonic and mode). The leg compares the product's key label and
  pitch-class counts with the oracle's counts and the golden label, and the planted key value must not be the product's.
- Q: What counts as "planted failing scope checks detected"? → A: The product's verdict is fail wherever the oracle's
  is fail (G01-G20 hold three failing checks each), and the kit's own test adds one lock file per kind whose target the
  output misses and one it meets; a product that passed a failing check would fail the test.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The product scores the scope by itself (Priority: P1)

A study custodian runs the kit's check on a base song, an edited output and a brief's lock and scope description. The
description names the scope track and the scope checks with their targets (for example "the Bass track's program is
34", "every Bass pitch is between 40 and 52"). The check counts the base notes (N_base) and the base notes in the scope
(N_scope) and decides every scope check from the output's notes, without anyone typing those numbers or verdicts in.

**Why this priority**: S11-8 requires that the product and the independent oracle agree on N_base, N_scope and every
verdict; before this the product took them from the oracle, so nothing was compared.

**Independent Test**: on MG-1102's product-leg cases the product's N_base, N_scope, E_max and verdicts equal the
oracle's results with 0 disagreements.

**Acceptance Scenarios**:

1. **Given** a lock and scope file naming the scope track and three checks, **When** the check runs on a base and an
   output, **Then** the result holds N_base (every base note), N_scope (base notes on the scope track with onset in the
   scope range), E_max = N_base + N_scope and one verdict per check.
2. **Given** an output whose scope track is missing, or an invalid output, **When** the check runs, **Then** every scope
   check fails and R_scope = N_scope.
3. **Given** a file that still carries N_base, N_scope or a `pass` verdict, **When** the check runs, **Then** it is
   refused (`locks_invalid`) and names the field: these are computed, not inputs.

---

### User Story 2 - The oracle comparison covers the scope fields (Priority: P1)

The oracle's product leg (MG-1102) gives the product only what a brief states (locks, scope track and range, the checks
with their targets) and compares N_base, N_scope, E_max and each verdict with the oracle's own result. The protocol's
"Not compared" list no longer names those fields.

**Why this priority**: it is the acceptance's proof; without it agreement is not shown.

**Independent Test**: `oracle.lock_contract` with the product leg reports 0 disagreements over every product-leg case,
including the new fields; a planted wrong verdict (a check whose target is changed so the oracle says fail) is detected.

**Acceptance Scenarios**:

1. **Given** the product-leg cases, **When** the leg runs, **Then** N_base, N_scope, E_max and every scope-check verdict
   are compared and agree (0 divergences).
2. **Given** the key cases (G21a-d), **When** the leg runs, **Then** the product's key label and pitch-class counts
   equal the oracle's and the research golden, and the planted key (relative minor, key-signature read, AS profile) is
   not what the product gives.
3. **Given** a planted failing check (a target that the output does not meet), **When** the leg runs, **Then** the
   product's verdict is fail, as the oracle's.

---

### User Story 3 - Existing kit evidence keeps its values (Priority: P2)

The kit's own S-1/S-2 hand-table tests and the 0 USD controls (MG-1103) are rewritten to state scope tracks and checks
instead of numbers and verdicts, and still give every hand value they gave before.

**Why this priority**: the change must not move any hand-typed expected value.

**Independent Test**: `evidence.r8_kit_ver_*` and `evidence.r8_kit_ctl_*` pass with unchanged expected values.

**Acceptance Scenarios**:

1. **Given** the S-2 table rows (G01-G20), **When** the check runs with the rewritten lock files, **Then** P, D_lock, E
   and acceptable are the typed values, and N_base 40 and N_scope 10 come out of the files.

### Edge Cases

- No scope in the file: N_scope = 0, E_max = N_base, no checks; the oracle reports these as not scored and they are not
  compared.
- A scope range that is not a whole number of bars at the base metre: refused (`locks_invalid`), as the oracle refuses
  such a case.
- A check kind outside the closed list (chord-at-bar, anything else): refused.
- `notes_per_bar` bounds are decimal text; the comparison is exact (integer cross products), never floating point.
- Key: a tie between keys, an empty or flat pitch-class distribution: the check fails (unknown is never met).
- The output has the scope track but no notes in the range: `pitch_range` passes, as MG-1102 FR-008 and its oracle
  define it today ("every pitch in range" holds for no notes); the R14 empty-window rule is MG-1132's change, not this
  one, and the product follows the oracle when MG-1132 lands.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `kit check` MUST compute N_base as the number of base note tuples on every track.
- **FR-002**: `kit check` MUST compute N_scope as the number of base note tuples on the scope track (matched by track
  name) whose onset lies in the scope range, half-open [start, end).
- **FR-003**: `kit check` MUST evaluate each scope check on the output's scope-track tuples in the scope range:
  `program` (the track's first program equals `value`), `pitch_range` (every pitch in [`min`, `max`]), `notes_per_bar`
  (count divided by the scope's bars, compared exactly with decimal `min` and `max`), `bar_count` (the scope's bars at
  the base metre equal `value`), `key` (the KK key of the scope notes' pitch-class counts equals `tonic` and `mode`; a
  tie or an undefined result fails). A missing scope track or an invalid output fails every check.
- **FR-004**: `kit check` MUST refuse a lock and scope file that carries `N_base`, `N_scope` or a check with `pass`, a
  check of another kind, a scope without a track, or a scope range that is not a whole number of bars.
- **FR-005**: The result MUST report N_base, N_scope, E_max, R_scope (0 when every check passes, else N_scope),
  `scope_checks_failed`, each check with its id, kind and verdict, and for a key check the pitch-class counts and the
  key found.
- **FR-006**: MG-1102's product leg MUST give the product the brief inputs only (locks, scope track and range, checks
  with targets) and compare N_base, N_scope, E_max and every verdict with the oracle's result; G21 joins the leg with
  the key label and pitch-class counts compared.
- **FR-007**: PROTOCOL.md's "Not compared" list MUST drop N_base, N_scope, E_max and the verdicts, and the S11-8 open
  item MUST be closed; the product's `reimport_equal` stays not compared.
- **FR-008**: Every existing hand-typed expected value of the kit tests and controls MUST stay unchanged.

### Key Entities

- **Lock and scope file (mg.kit.locks/1)**: locks, scope {track, start, end}, scope checks [{id, kind, targets}].
- **Check result (mg.kit.check/1)**: adds `checks` (id to pass/fail), per-check kind, and key details; N_base, N_scope,
  E_max now computed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 disagreements between product and oracle on N_base, N_scope, E_max and verdicts over every product-leg
  case.
- **SC-002**: 4 of 4 key cases give the oracle's key label; 3 of 3 planted keys are rejected.
- **SC-003**: Every file carrying a computed field as input is refused (3 of 3 planted inputs: N_base, N_scope, pass).
- **SC-004**: 0 hand-typed expected values changed in the kit and controls tests.

## Assumptions

- The closed check list is MG-1102 FR-008 plus key; R14 section 2 rules (empty RANGE window, BARS from T_end, KEY over
  every non-DRUMS scope track, open end window) are MG-1132, not this feature.
- The key method is the product's Krumhansl-Kessler estimate on pitch-class counts (KK profile, notes only, count
  input), which MG-1049's oracle reproduces independently; no other profile is in scope.
- No study claim cites S11-8 until this feature is recorded pass (stated in PROTOCOL.md).
