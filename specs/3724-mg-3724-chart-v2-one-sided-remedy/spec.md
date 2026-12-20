# Feature Specification: CHART remedy round 2, parent-fixed families and capped hook_development and energy_arc

**Feature Branch**: `feat/mg-3716-3718-v4-gates`
**Created**: 2026-12-19 (round 1); reworked 2026-12-19 (round 2)
**Status**: Draft
**Input**: MG-3724, owner decision 309 ("B: one more fix round"), research chart2 §22. These rules were written after
§21's result was seen, and that is disclosed. Round 1 (owner decision 302, research §17: hook_development and energy_arc
turned into one-sided P5/P95 gates through v2 rules files) is withdrawn; its record stays in Git (commit 7e96b5c44d) and
in MidiGenesis-tmp/chart2/s9-remedy-caa5967027. Everything else on the remedy branch is unchanged: D2, D3, D5, D6 (the
note-count floor max(15%, 1)), MG-3721, MG-3722, MG-3726, the hook row read as not measured in §9, and the fold-0 sample
and operators.

## Clarifications

### Session 2026-12-19 (round 2)

- Q: Are new rules files needed? → A: No. The locked rules files are used as they are in every genre (hook_development
  and energy_arc graded P5→P75 / P95→P25 per genre, as locked). The round-1 v2 files are not used.
- Q: Which families does an edit's CHART average over in a check? → A: The families scored in the parent (status
  `scored` in the parent's single-song result), fixed by the parent (R1).
- Q: Does headroom assume the gate passes? → A: Yes. Headroom is the upper bound of the graded part (gate 1): the
  mean over the title's scored families with hook_development and energy_arc at the title's own value and every other
  scored family at 1.0.
- Q: In the §9 analysis, what is compared for a rise? → A: Unchanged from round 1: the edit's CHART in the check (now
  the credited graded part times the gate) against the parent's graded value, beyond the C0 noise; rises per family are
  read from the credited values, and the edit's own values are reported beside them for the two capped families.
- Q: Does the parent's own result in a check change? → A: No. The parent is scored as a single song; only the edit's
  graded part and CHART use the credited families. The edit's own single-song graded value stays in the report as
  `graded_own`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The family set is fixed by the parent (Priority: P1)

Research needs a check in which deleting material cannot raise the CHART by turning a low family unmeasurable, and
making a family measurable earns nothing.

**Why this priority**: §21 found this missing-data path in every genre (the pooled C10 rise).

**Independent Test**: planted parent and edits in a check; read the edit's credited families and CHART.

**Acceptance Scenarios**:

1. **Given** a parent with a scored family, **When** the edit empties that family's material so it is unscored,
   **Then** the family counts as 0 in the edit's CHART and the CHART does not rise (AC-3a).
2. **Given** a family unscored in the parent and scored in the edit, **Then** it is left out of the edit's CHART (AC-3c).
3. **Given** a single song with no parent (`target score`), **Then** its CHART is unchanged from before.

### User Story 2 - hook_development and energy_arc credited no higher than the parent (Priority: P1)

**Why this priority**: §9 showed that the damaging operators raise exactly these two families.

**Independent Test**: planted parent and an edit that raises one capped family.

**Acceptance Scenarios**:

1. **Given** an edit that raises hook_development or energy_arc, **When** it is checked, **Then** the credited value of
   that family equals the parent's value (AC-3b); a fall is credited as the edit's lower value.
2. **Given** a no-op edit (the parent itself), **Then** the edit's CHART equals the parent's CHART (AC-1).
3. **Given** the check report, **Then** it names the rule and lists, per parent-scored family, the edit's own value,
   the parent's value and the credited value.

### User Story 3 - One §9 rerun for research's ruling (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the branch binary and the locked rules, **When** the §9 method of s9-remedy-caa5967027 is rerun once,
   **Then** the report gives C0-C10 pooled 7, pooled 8 and per genre on the all and eligible sets with the unchanged
   bars, C1 per genre, rises per family (the two capped families 0 by construction, said in the report), the raw per-op
   hook refusal counts and the sentence that the hook lock is not tested by §9 (it is tested by MG-3718's planted
   tests) (AC-2).
2. **Given** the v1 165, **Then** their single-song CHART equals the lock (median 0.870, 114 below 0.90), any difference
   listed per family (AC-1).
3. **Given** the v1 165, **Then** the report gives the count of titles whose highest reachable CHART under R2 reaches
   0.90 (AC-4); per-title values stay in MidiGenesis-tmp.
4. **Given** Pop C1 over 5% after R2 on the all set or either eligible set, **Then** Pop is reported unlocked and descriptive, with no further rule change (R3).

### Edge Cases

- Parent with no scored family: the edit's CHART graded part is 0 (nothing to average), as for a song with none.
- A capped family unscored in the edit but scored in the parent: counts 0 (R1 before R2; min(0, parent) = 0).
- A capped family unscored in the parent: left out (R1), so the cap never applies.
- Gate failures still zero the CHART as before; the credited graded part changes only the graded mean.
- Funk scores through the RnB file (alias), as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In a check, the edit's graded part MUST be the mean, over the families scored in the parent, of the
  credited values; a parent-scored family unscored in the edit MUST count 0; a family unscored in the parent MUST be
  left out (R1).
- **FR-002**: In every genre, the credited value of hook_development and energy_arc MUST be min(edit, parent); every
  other family is credited at the edit's own value (R2).
- **FR-003**: The single-song score (no parent), the parent's result in a check and every gate row MUST be unchanged.
- **FR-004**: The check report MUST name the rule and list per parent-scored family the edit's own value (or unscored),
  the parent's value and the credited value, and keep the edit's own single-song graded value (`graded_own`) beside the
  credited one.
- **FR-005**: The locked rules files MUST be used unchanged (SHA256SUMS verify before and after the run); the round-1 v2
  rules files are withdrawn from the plan.
- **FR-006a**: The §9 bars MUST be the unchanged bars of §22, on pooled 7, pooled 8 and each genre, all and both
  eligible sets: C1, C2, C5 rise share <= 5% (C1 the sanity bar, per genre); C3, C4, C9, C10 no rise; C6 >= 95% with no
  gain; C7, C8 rise share <= 5%. A rise is the edit's CHART above the parent's graded value by more than the C0 noise
  (the largest |C0 graded - parent graded| in the set); zero-length-flag files are excluded.
- **FR-006**: The §9 rerun MUST be one run with no tuning after it (AC-5); if a bar fails apart from the R3 fallback,
  there is no re-lock and the result goes to the owner with option A as the default.
- **FR-007**: Committed files MUST hold counts only; charts, datasets, per-title scores and path lists stay in
  MidiGenesis-tmp.

### Key Entities

- **Credited family**: per parent-scored family, {own, parent, credited, capped}.
- **Headroom**: per v1 title, the mean over its scored families with the capped families at its own value and the
  others at 1.0.

## Success Criteria *(mandatory)*

- **SC-001**: Three planted tests (AC-3 a, b, c) pass, and a no-op check gives the parent's CHART.
- **SC-002**: The v1 165 single-song CHART equals the lock: median 0.870, 114 below 0.90.
- **SC-003**: The combined report (md, json, SHA256SUMS) exists in MidiGenesis-tmp/chart2 with every bar, C1 per genre,
  rises per family, the hook refusal counts and the headroom count.
- **SC-004**: lock/SHA256SUMS verifies after the run.

## Assumptions

- The §9 harness reads the hook row as not measured, as in round 1 (the corpus has no hook trace).
- The pooled bar is the 7 locked genres; Rock is reported per genre and in the 8-genre pool, as in round 1.
- Cost stated for the owner: titles whose hook_development or energy_arc is low cannot reach 0.90 through those families.
