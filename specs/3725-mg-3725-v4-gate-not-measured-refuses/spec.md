# Feature Specification: a v4 gate that cannot measure refuses the edit

**Feature Branch**: `feat/mg-3724-3725-relock` (first written on `feat/mg-3716-3718-v4-gates`)
**Created**: 2026-12-19
**Status**: Draft
**Input**: MG-3725, research P1 (proposals-20261219, evidence §16a), as narrowed by research's binding rule
research-chart2.md §25 (2026-12-19): an unmeasured gate never passes unnamed. A configured v4 target-check gate whose
input is missing in the edit refuses with reason `<gate>_not_measured`; a gate term the parent itself cannot measure is
not applied to the edit and is named instead (it does not refuse). Extends MG-3718 (hook gate).

## Clarifications

### Session 2026-12-19

- Q: Does a gate term whose value is unknown in both songs make gate_term unmeasured? → A: Superseded by research's
  binding rule (research-chart2.md §25, 2026-12-19; see Session 2026-12-19 b below). The earlier strict reading would
  have made funk titles 114 and 139 unable to pass whatever the edit, which the §9 test of the lock never covered.
- Q: Does a gate the rules file does not configure (no range family, no gate-role terms) refuse? → A: No. It is the
  rules author's choice, not a missing measurement; the v4 row says `not_configured`. Every locked CHART rules file
  configures all six fault families and has gate-role terms, so no CHART check is affected (reversible lead decision;
  the synthetic test rules that configure only some gates keep working).
- Q: Which exit code does a check refused only by `<gate>_not_measured` return? → A: 5, the existing fail code; the
  reason names the cause, so no new exit code is added.
- Q: Does the refusal reach `editGates` (the edit-gate function)? → A: Superseded by research's ruling of 2026-12-20
  (Session 2026-12-20 below): editGates never refuses an unconfigured or other unmeasured row, but a gate term lost in
  the edit (case b) fails there exactly as in `target check`.

### Session 2026-12-19 b (research-chart2.md §25, binding)

- Q: How is a gate term judged by what the parent and the edit can measure? → A: (1) Unknown in the parent: not applied
  to the edit, named under the gate_term row's not_measured list on both sides of a check, the row keeping the status it
  would have without the term, no refusal. (2) Known in the parent, unknown in the edit: refuses with
  `gate_term_not_measured`, the term named. (3) Unknown in the parent, known in the edit: applied to the edit's own band;
  outside it fails as `gate_term`.
- Q: What did the bug look like? → A: development.transformation_diversity is unknown on funk titles 114 and 139 in both
  songs; target score and the v1 side skipped it, while the v4 side said `gate_term not_measured` with an empty detail.
- Q: Must a no-op check give the single-song CHART exactly? → A: Yes (§25.5). When every credited family value equals the
  parent's, the credited GRADED is the parent's own value, bit for bit (on 139 it differed by about 2e-16 before).
- Q: Does target score change? → A: No; the not_measured list is added only to a check's rows, so score output stays
  byte-identical.
- Q: Where is an unknown term named, and what if every gate term is unknown in the parent? → A: In a `not_measured`
  key of the gate_term row (a list of {metric, v1}; v1 is null when the parent cannot measure it), present only when
  a term is unknown, so other rows keep their bytes. The `detail` keeps its meaning (moved terms, or the string
  `gate_term_not_measured` on a refusal). When every gate term is unknown in the parent and the edit, the v4 row passes
  as the single-song row does, with every term named (reversible lead decision: §25 says the term is not applied and
  does not fail the edit).
- Q: What does "the same status on both sides" mean when the v1 row is "reported" (gate terms outside their band in
  the parent, as on 114)? → A: The unknown term itself is reported identically on both sides (named, not applied). The
  row status follows the other terms: the v1 side keeps its single-song status, the v4 side its parent-relative status;
  neither is changed by the unknown term (reversible lead decision, consistent with §25.2: 139 passes, 114 is reported
  on v1 and passes on v4).

### Session 2026-12-20 (research's ruling on 9b87a68b48)

- Q: Must the text output of `target check` name the unmeasured gate terms too? → A: Yes. For each side whose gate_term
  row lists terms, one line `<side> chart.gate.gate_term not measured: <metric> (parent: measured|not measured) ...`.
- Q: How is "every gate term unknown in the parent" made visible? → A: The gate_term row carries
  `gate_terms_all_unmeasured: true` (on the v1 side when the parent measures none of them, on the v4 side when none is
  applied), and the text line ends with `[gate_terms_all_unmeasured]`.
- Q: Does case b behave differently in the edit-gate function? → A: No; there is one behaviour. §9 runs `target check`
  itself (run.py), where case b refuses with `gate_term_not_measured` and exit 5. The edit-gate function used by factory
  and morph previews fails the same row the same way (status fail, reason `gate_term_not_measured`, the edit zeroed);
  it never reports that row as pass.
- Q: Where do the per-reason refusal counts come from? → A: From research's next §9 rerun (SC-003), not this branch.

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

### User Story 2 - No configured gate passes unnamed while unmeasured (Priority: P1)

A gate row of the v4 side is "not measured" when the check lacks what that gate compares. Today such a row has status
`not_measured` and does not lower the gate value, so the edit passes. Two cases are told apart:

- the gate is configured (or, for the hook, always required by a check) but its input is missing: the hook has no
  definition; range or parse is configured but gives no count; a gate-role term is known in the parent and unknown in
  the edit; one of clash, wrong_chord, clutter, stab is configured but gives no count. This refuses with
  `<gate>_not_measured`.
- the rules file does not configure the gate at all (no range or parse family, no gate-role terms, none of the four
  fault_rise families). This is the rules author's choice, not a measurement gap: the row says so with status
  `not_configured` and does not refuse.

**Independent Test**: for each gate, a planted check with that gate's input removed, and one with the gate unconfigured.

**Acceptance Scenarios**:

1. **Given** rules with the range family and a v4 song whose range count is missing, **Then** v4 fails with
   `range_not_measured` (likewise `parse_not_measured`, `fault_rise_not_measured`).
2. **Given** rules with a gate-role term known in the parent and unknown in the edit, **Then** `gate_term_not_measured`,
   the term named in the row's not_measured list (planted case b).
2a. **Given** a gate-role term unknown in both songs (funk 114/139), **Then** no refusal; the term is named under
   not_measured on the v1 and v4 sides, both rows have the same status, and a no-op check's v4 CHART equals v1's bit for
   bit (planted case a).
2b. **Given** a gate-role term unknown in the parent and known in the edit, **Then** it is applied to the edit's band:
   outside fails as `gate_term` (kind "outside the band (not measured in the parent)"), inside passes (planted case c).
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
3. **Given** the edit-gate function (`editGates`, used by factory and morph previews), **Then** it does not refuse
   unconfigured or other `not_measured` rows, but a gate term lost in the edit (case b) fails its gate_term row with
   `gate_term_not_measured` and zeroes the edit, as in `target check`; that row is never reported as pass.

### Edge Cases

- Several gates unmeasured: each is listed, in the fixed gate order.
- Several gate terms with mixed cases: a moved term fails the row as `gate_term` (the moved list wins); otherwise a term
  lost in the edit refuses as `gate_term_not_measured`; terms unknown in the parent never refuse. Every unknown term is
  named.
- editGates shares the parent-relative gate_term row: cases (a), (b) and (c) behave there exactly as in `target check`.
- Hook record present with a refused status (MG-3687): measured, unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On the v4 side of `target check`, every gate row whose status would be `not_measured` MUST instead have
  status `fail` and detail `<gate>_not_measured`, and `<gate>_not_measured` MUST be in v4's reasons, in the fixed gate
  order, unless the rules file does not configure that gate (range, parse, gate_term, fault_rise), in which case the
  row's status MUST be `not_configured` and it MUST NOT refuse. Whether the gate_term row is unmeasured follows FR-007. The hook and the always-measured gates are never
  `not_configured`.
- **FR-002**: The hook gate without any hook definition MUST give `hook_not_measured` (replacing MG-3718's text "hook
  not measured" and reason `hook`).
- **FR-003**: `target score` and the v1 side of a check MUST NOT refuse a `not_measured` row, and target score output
  stays byte-identical. The edit-gate function (`editGates`) MUST NOT refuse an unconfigured or other `not_measured`
  row, except that its gate_term row follows FR-007 exactly as `target check` does: a gate term known in the parent and
  unknown in the edit (case b) MUST fail that row with reason `gate_term_not_measured` and zero the edit; it MUST NEVER
  be reported as pass. There is one case-b behaviour: `target check` (which §9 runs itself) refuses it with exit 5.
- **FR-004**: The schema ids MUST stay `mg.target.check/1` and `mg.target.score/1`; codes stay `chart.gate.<gate>`.
- **FR-005**: The CLI help and docs/cli/README.md MUST say that an unmeasured gate refuses with `<gate>_not_measured`.
- **FR-006**: A check refused only by unmeasured gates MUST exit 5, as any failed check does.
- **FR-007** (research §25): gate terms MUST follow the parent: unknown in the parent → not applied, named, no refusal;
  known in the parent and unknown in the edit → `gate_term_not_measured`; unknown in the parent and known in the edit →
  applied to the edit's own band; known in both → judged as before (inside stays inside, outside may not move further
  out). Each unknown term MUST be named (metric and parent value) in the gate_term row of a
  check, on the v1 and v4 sides; target score rows stay unchanged.
- **FR-008** (research §25.5): when every credited family value of the edit equals the parent's, the v4 GRADED and CHART
  MUST equal the parent's single-song values bit for bit.
- **FR-009** (research ruling 2026-12-20): the text output of `target check` MUST name every gate term listed under a
  gate_term row's not_measured list, per side, with whether the parent measured it.
- **FR-010** (research ruling 2026-12-20): when every gate term is unknown in the parent, the gate_term row MUST carry
  `gate_terms_all_unmeasured: true` (v1 side: none measured in the parent; v4 side: none applied) and the text line MUST
  show `[gate_terms_all_unmeasured]`; the row still does not refuse.

### Key Entities

- **Gate row**: reason, code, status (pass, fail, reported, not_measured; on the v4 side of a check also
  not_configured), detail.
- **Refusal reason**: `<gate>_not_measured`, one of `range`, `parse`, `hook`, `gate_term`, `note_count`, `register`,
  `chord_track`, `lanes`, `onset_shift`, `fault_rise`, `velocity_only` with the suffix.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted test (analysis.gate_not_measured_refuses), each of hook, range, parse, gate_term and
  fault_rise refuses with its own reason, and a fully measured check has no `_not_measured` reason.
- **SC-001a**: The same test covers research §25 cases a (both unknown: no refusal, named on both sides, no-op CHART
  bit-equal), b (lost in the edit: `gate_term_not_measured`) and c (unknown in the parent: out of band fails, in band
  passes).
- **SC-002**: The v1 165 `target score` results are identical before and after (combined §9 rerun record).
- **SC-001b**: `cli.fault_check` runs `target check` on a parent/edit pair (the edit drops the drum kit, so
  groove.kick_bass_alignment is measured only in the parent): case b exits 5 with `gate_term_not_measured` and the text
  names the term; the reverse pair passes the term in band; the edit checked against itself names the term on both
  sides with `gate_terms_all_unmeasured` and does not refuse for it. The unit test shows editGates failing case b.
- **SC-003**: The next §9 rerun (research) reports how many C0 and variant rows each `<gate>_not_measured` reason refuses.

## Assumptions

- The hook trace is absent from the §9 corpus (research 16b), so the §9 harness reads its rows as before and reports
  `hook_not_measured` counts separately rather than as an edit verdict.
- The remaining gates (note_count, register, chord_track, lanes, onset_shift, velocity_only) are always measured today;
  they refuse only if a future change leaves them without a row.
- Offline, deterministic, Qt-free; no new CLI options.
