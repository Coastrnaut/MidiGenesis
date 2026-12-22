# Feature Specification: MG-3362 Control-to-metric sweep with a planted inert control

**Feature Branch**: `feat/spec-ahead-9`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Full-review group DRAFT-05b (owner decision 297, group R7-G097). Its two acceptance criteria share one wording: "each
control moves its metric; planted inert control detected". Source asks: P-E-0158 and RR19-0025.

## Background: what exists on main

- MG-2791 wired the composition wizard's Complexity and Creativity dials. Complexity moves every section energy by
  (complexity - 0.5) x 0.6, within 0 to 1. A GUI test checks that the song changes, but nothing measures by how much, or
  checks that nothing else moves.
- MG-653 sweeps each drum engine's energy, to find dead zones (`core.r6_energy_response`).
- MG-929 holds a Spearman rank correlation and E43's 0.8 threshold, for level sets. These are degradations, not steering
  controls.
- No harness sweeps a person-facing steering control over settings, seeds and presets, and checks both that its target moves
  and that key, tempo, metre and section count stay put.

## Which source ask each criterion stands for

| AC | Source ask | What that ask adds | Covered by |
|----|-----------|--------------------|------------|
| AC-1 | P-E-0158 | Every registered control reaches rho >= 0.8 to its target. Off-target fields are unchanged, and a planted inert control is caught. | US1 (every control in the table), US2 (inert and off-target plants) |
| AC-2 | RR19-0025 | The exact design: 5 settings x 8 seeds x 3 presets, with Complexity as the named control, and key, tempo, metre and section count as the off-target fields. | US1 scenario 1 (Complexity on that design), FR-002 |

The draft's three rows map as follows:
- Complexity reaches rho >= 0.8, and a shuffled-setting fixture falls below: US1 scenarios 1 and 2;
- off-target fields stay unchanged, and a planted tempo control fails: US2 scenario 2;
- the inert control is caught: US2 scenario 1.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run).

- Q: Which seeds does the default design use? → A: eight consecutive seeds starting at 20261203, the project's experiment seed
  base, listed in the report.
- Q: What does the `energy` control set? → A: every section's energy, set to the setting value (0, 0.25, 0.5, 0.75, 1).
  Complexity is applied through the wizard dial with Creativity held at 0.5.
- Q: When is a control `weak` rather than `inert`? → A: `weak` means the target moves in at least one cell, but the median rho
  is below 0.8 (with at least half of the cells defined). `inert` means it never moves.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each steering control moves its target (Priority: P1)

A developer, or a reviewer of the controls, runs the sweep. For each control in the control table, it reports the median
Spearman rho between the setting and the control's target observable, and says whether the control is `responsive`.

**Why this priority**: a control whose effect is not measured cannot be described honestly to the musician.

**Independent Test**: run the sweep on the shipped design and read the per-control verdicts.

**Acceptance Scenarios**:

1. **Given** the Complexity dial, with 5 settings (0, 0.25, 0.5, 0.75, 1), 8 seeds and 3 genre presets, all offline, **When**
   the sweep runs, **Then** the median rho over the 24 preset-and-seed cells between the setting and Complexity's target
   observable is reported. The control is `responsive` when it is at least 0.8.
2. **Given** the same sweep with the settings shuffled against the songs (the shuffled-setting fixture), **When** it is scored,
   **Then** the median rho is below 0.8 and the control is not `responsive`. The threshold is therefore not met by chance.
3. **Given** any control, **When** the sweep runs twice, **Then** the report bytes are identical.

---

### User Story 2 - Inert controls and leaking controls are caught (Priority: P1)

The sweep fails a control that does nothing, and a control that moves a field it must not touch.

**Why this priority**: both asks require the planted failures to be caught.

**Independent Test**: two planted controls, used only by the test.

**Acceptance Scenarios**:

1. **Given** a planted control that changes nothing in the request, **When** it is swept, **Then** its verdict is `inert`: every
   cell has the same target value at every setting. The sweep exits with a failure status.
2. **Given** a planted control that also changes the tempo, **When** it is swept, **Then** its verdict is `off_target`. It names
   the field (tempo) and the settings where it moved, and the sweep exits with a failure status.
3. **Given** the shipped controls, **When** they are swept, **Then** key, tempo, metre and section count are identical across
   the 5 settings in every cell.

### Edge Cases

- A control whose target is constant at every setting in some cells but not in others: rho is computed only where it is
  defined. Cells with an undefined rho are counted and reported. When fewer than half of the cells have a defined rho (12
  of 24 on the default design), the verdict is `undetermined`, not a pass.
- A control with a stepped (non-monotone) effect, such as Creativity: it is not in the control table until research gives it a
  target observable (Assumptions). The sweep does not force a rho on it.
- Generation failure in one cell: the cell is `unavailable` and is counted. It is never read as "no change".
- Stored projects are not touched. The sweep makes new songs in memory only and writes nothing unless `--out` is given.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A control table MUST list each swept control with:
  - its id;
  - how a setting is applied to a compose request;
  - its target observable and the expected sign;
  - its off-target fields.

  The shipped table holds `complexity` (the MG-2791 dial) and the request's section `energy`.
- **FR-002**: `studio lab sweep [--control ID] [--settings 5] [--seeds 8] [--presets P1,P2,P3]` MUST:
  - make each song offline, with the native engine only;
  - compute the target observable and the off-target fields of every song;
  - report, per control: median rho, the cells with a defined rho, the verdict (`responsive`, `weak`, `inert`, `off_target`
    or `undetermined`), and for off_target the field and settings that moved.

  The default design is 5 x 8 x 3, with the presets named in the plan.
- **FR-003**: The threshold MUST be rho >= 0.8 on the median over the cells. `weak` means the target moves somewhere, but the
  median is below 0.8. When several rules apply, the order is `off_target`, `inert`, `undetermined`, `responsive`, `weak`. `inert` means the target is identical at every
  setting in every cell. `off_target` means any off-target field differs between settings in any cell. It takes precedence
  over the other verdicts.
- **FR-004**: The exit code MUST be 0 when every swept control is `responsive`, and 5 (validation) otherwise. The report is
  given in both cases. An unknown control or preset, or fewer than 3 settings, exits 2 (usage) with no report.
- **FR-005**: The target observable of both shipped controls is mean note velocity, and notes per bar is reported beside it.
  Both are fields of the sweep report. They are not
  metric registry rows (decision 325), and no metric read by the CHART changes meaning.
- **FR-006**: No provider call, no network and no spend. The core part stays Qt-free. Repeated runs are byte-identical.

### Key Entities

- **Control entry**: id, apply rule, target observable, sign, off-target fields.
- **Sweep report**: schema `mg.lab.sweep/1`, the design (settings, seeds, presets), and per control: cells, median_rho,
  defined_cells, verdict, moved (field and settings).

## Success Criteria *(mandatory)*

- **SC-001**: Complexity is `responsive` on the 5 x 8 x 3 design (AC-2), and every control of the shipped table is
  `responsive` (AC-1).
- **SC-002**: 3 of 3 planted fixtures are caught: shuffled settings are not responsive, the inert control is `inert`, and the
  tempo control is `off_target`.
- **SC-003**: Two runs give the same bytes, and the sweep's 120 songs per control are made with no outbound connection.

## Assumptions

- Target observables, as the smallest testable reading:
  - Complexity: mean note velocity, positive sign, because it moves section energy, which MG-894 turns into velocity;
  - energy: the same.

  Promoting either one to a registered metric, or giving Creativity a target, **needs a research or owner ruling** (decision
  325). Until then, Creativity stays out of the table.
- Estimate: about 3 h. Proposed splits:
  - MG-3362 (core sweep and CLI);
  - MG-3362b (showing the measured effect in the wizard's tooltips, a GUI split for the studio window slot).
- A committed sweep report is not part of this feature. The report is printed or written to `--out` only.
