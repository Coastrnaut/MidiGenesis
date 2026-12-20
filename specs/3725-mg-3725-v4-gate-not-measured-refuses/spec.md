# Feature Specification: a v4 gate that cannot measure refuses the edit

**Feature Branch**: `feat/mg-3716-3718-v4-gates`
**Created**: 2026-12-19
**Status**: Draft
**Input**: MG-3725, research P1 (proposals-20261219, evidence §16a): "No gate may pass silently as not_measured." Every
v4 target-check gate that cannot measure refuses with reason `<gate>_not_measured`. Extends MG-3718 (hook gate).

## Clarifications

### Session 2026-12-19

- Q: Does a gate term whose value is unknown in both songs make gate_term unmeasured? → A: Yes. An unknown value can hide
  a move, so the gate cannot say the edit kept it; the strict reading of P1 ("no gate may pass silently") is taken
  (reversible lead decision; the §9 rerun reports how many rows it refuses).
- Q: Does a gate the rules file does not configure (no range family, no gate-role terms) refuse? → A: No. It is the
  rules author's choice, not a missing measurement; the v4 row says `not_configured`. Every locked CHART rules file
  configures all six fault families and has gate-role terms, so no CHART check is affected (reversible lead decision;
  the synthetic test rules that configure only some gates keep working).
- Q: Which exit code does a check refused only by `<gate>_not_measured` return? → A: 5, the existing fail code; the
  reason names the cause, so no new exit code is added.
- Q: Does the refusal reach `editGates` (the §9 harness's edit gate)? → A: No. editGates measures edits for research
  and keeps `not_measured`; only the v4 verdict of `target check` refuses.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An unmeasured hook refuses by name (Priority: P1)

A person checks an edit (`target check V1 V4`) with no hook definition. Today the hook gate fails with the text "hook
not measured" under the reason `hook`. They need the refusal to carry the reason `hook_not_measured`, so a harness can
tell "the hook moved" from "the hook could not be measured".

**Independent Test**: a planted check with no hook definition and no hook record.

**Acceptance Scenarios**:

1. **Given** a planted v1/v4 pair and no hook definition, **When** the check runs, **Then** v4's gate value is 0, the
   hook row has status fail and detail `hook_not_measured`, and v4's reasons list `hook_not_measured` (AC-1).
2. **Given** the same pair with a hook definition, **When** the check runs, **Then** the hook row is measured (pass or
   fail as before) and no `_not_measured` reason appears.

---

### User Story 2 - No configured gate passes while unmeasured (Priority: P1)

A gate row of the v4 side is "not measured" when the check lacks what that gate compares. Today such a row has status
`not_measured` and does not lower the gate value, so the edit passes. Two cases are told apart:

- the gate is configured (or, for the hook, always required by a check) but its input is missing: the hook has no
  definition; range or parse is configured but gives no count; gate-role terms exist but a value is unknown in either
  song; one of clash, wrong_chord, clutter, stab is configured but gives no count. This refuses with
  `<gate>_not_measured`.
- the rules file does not configure the gate at all (no range or parse family, no gate-role terms, none of the four
  fault_rise families). This is the rules author's choice, not a measurement gap: the row says so with status
  `not_configured` and does not refuse.

**Independent Test**: for each gate, a planted check with that gate's input removed, and one with the gate unconfigured.

**Acceptance Scenarios**:

1. **Given** rules with the range family and a v4 song whose range count is missing, **Then** v4 fails with
   `range_not_measured` (likewise `parse_not_measured`, `fault_rise_not_measured`).
2. **Given** rules with gate-role terms and a song whose gate-term value is unknown, **Then** `gate_term_not_measured`.
3. **Given** rules without the range family (or without gate terms, parse, fault_rise families), **Then** that row has
   status `not_configured` and v4 does not refuse for it.
4. **Given** a refusal, **Then** the row keeps its code `chart.gate.<gate>`, its status is `fail`, its detail is the
   string `<gate>_not_measured`, and v4's CHART is 0 (AC-2).

---

### User Story 3 - Scores and the v1 side are unchanged (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the v1 165 parents, **When** `target score` runs before and after, **Then** every result is byte-identical
   (AC-3); `target score` keeps reporting `not_measured` rows without refusing.
2. **Given** a check, **Then** the v1 side's rows keep status `not_measured` where they did before.
3. **Given** the edit-gates function used by the §9 harness (`editGates`), **Then** it keeps `not_measured` rows as
   before (it is a measurement of edits, not a verdict).

### Edge Cases

- Several gates unmeasured: each is listed, in the fixed gate order.
- A gate measured on one term but unknown on another (gate_term): unmeasured; a moved measured term still fails it as
  `gate_term` (the moved list wins, as today).
- Hook record present with a refused status (MG-3687): measured, unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On the v4 side of `target check`, every gate row whose status would be `not_measured` MUST instead have
  status `fail` and detail `<gate>_not_measured`, and `<gate>_not_measured` MUST be in v4's reasons, in the fixed gate
  order, unless the rules file does not configure that gate (range, parse, gate_term, fault_rise), in which case the
  row's status MUST be `not_configured` and it MUST NOT refuse. The hook and the always-measured gates are never
  `not_configured`.
- **FR-002**: The hook gate without any hook definition MUST give `hook_not_measured` (replacing MG-3718's text "hook
  not measured" and reason `hook`).
- **FR-003**: `target score`, the v1 side of a check and `editGates` MUST keep their `not_measured` rows unchanged.
- **FR-004**: The schema ids MUST stay `mg.target.check/1` and `mg.target.score/1`; codes stay `chart.gate.<gate>`.
- **FR-005**: The CLI help and docs/cli/README.md MUST say that an unmeasured gate refuses with `<gate>_not_measured`.
- **FR-006**: A check refused only by unmeasured gates MUST exit 5, as any failed check does.

### Key Entities

- **Gate row**: reason, code, status (pass, fail, reported, not_measured; on the v4 side of a check also
  not_configured), detail.
- **Refusal reason**: `<gate>_not_measured`, one of `range`, `parse`, `hook`, `gate_term`, `note_count`, `register`,
  `chord_track`, `lanes`, `onset_shift`, `fault_rise`, `velocity_only` with the suffix.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted test (analysis.gate_not_measured_refuses), each of hook, range, parse, gate_term and
  fault_rise refuses with its own reason, and a fully measured check has no `_not_measured` reason.
- **SC-002**: The v1 165 `target score` results are identical before and after (combined §9 rerun record).
- **SC-003**: The combined §9 rerun reports how many C0 and variant rows each `<gate>_not_measured` reason refuses.

## Assumptions

- The hook trace is absent from the §9 corpus (research 16b), so the §9 harness reads its rows as before and reports
  `hook_not_measured` counts separately rather than as an edit verdict.
- The remaining gates (note_count, register, chord_track, lanes, onset_shift, velocity_only) are always measured today;
  they refuse only if a future change leaves them without a row.
- Offline, deterministic, Qt-free; no new CLI options.
