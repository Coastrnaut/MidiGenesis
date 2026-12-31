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
- MG-894: section energy also scales the velocity of every engine's notes. That is why loudness can move while the number of notes
  stays the same, and why loudness takes no part in the verdict here.
- MG-929 holds a Spearman rank correlation and E43's 0.8 threshold, for level sets. These are degradations, not steering
  controls.
- No harness sweeps a person-facing steering control over settings, seeds and presets, and checks both that its target moves
  and that key, tempo, metre and sections stay put.

## Which source ask each criterion stands for

| AC | Source ask | What that ask adds | Covered by |
|----|-----------|--------------------|------------|
| AC-1 | P-E-0158 | Complexity and section energy each move notes per bar in each of three presets, or the report names the preset where they do not. Creativity is listed as "not swept: it acts as steps". A planted control that does nothing is inert. | US1 (every control in the table), US2 (inert and off-target plants) |
| AC-2 | RR19-0025 | Complexity on 5 settings x 8 seeds x 3 presets; key, tempo, metre and sections stay the same. | US1 scenario 1 (Complexity on that design), US2 scenario 3, FR-002 |

The draft's three rows map as follows:
- Complexity against rho >= 0.8, and a shuffled-setting fixture below it: US1 scenarios 1 and 2;
- off-target fields stay unchanged, and a planted tempo control fails: US2 scenario 2;
- the inert control is caught: US2 scenario 1.

A **cell** is one preset and one seed, with its songs at every setting.

## Clarifications

### Session 2026-12-25 (research's sentences; they replace every older reading in this folder)

- The target of both shipped controls is notes per bar: all notes of the song divided by its bars; a song without notes has 0.
  Loudness is reported beside it and takes no part in the verdict: the mean over parts of each part's mean velocity, using only
  parts that have notes at every setting of the cell; with no such part it is null, never 0. The report says 'busier' for the
  target, never 'more complex' or 'better'.
- The verdict is made per preset and for the control. A preset is responsive when the median rho of its cells is at least 0.8,
  where a cell whose target is the same at every setting counts as rho 0. The control is responsive only when every preset is.
  Otherwise it takes the first verdict in the order that any preset has, and the report names the preset.
- Order: off_target, undetermined, inert, reversed, weak, responsive. A cell with a failed compose is unavailable and enters no
  median. undetermined: fewer than half of the preset's cells are available. inert: at least half are available and the target is
  the same at every setting in every available cell. reversed: the median times the expected sign is -0.8 or lower. weak:
  anything else below 0.8.
- Off-target fields are compared over the whole song: every tempo and metre change with its position, the key, and the number,
  labels and bars of the sections.
- The report gives a verdict per preset for Complexity and section energy on the 5 x 8 x 3 design. The test pins the verdicts
  that were found. Any verdict other than responsive goes to research with the report and is named in the ledger note; the
  design, the presets and the 0.8 are not changed to improve it.
- AC-1: Complexity and section energy each move notes per bar in each of three presets, or the report names the preset where they
  do not; Creativity is listed as 'not swept: it acts as steps'. A planted control that does nothing is inert [planted: constant
  cells left out of the median]. AC-2: Complexity on 5 settings x 8 seeds x 3 presets; key, tempo, metre and sections stay the
  same [planted: a control that adds an accelerando after bar 1].
- The full design is made once and the cases read that one result; the repeat case uses 2 seeds and 1 preset.
- `--out` refuses an existing file with exit 2 and names it.

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run).

- Q: Which seeds does the default design use? → A: eight consecutive seeds starting at 20261203, the project's experiment seed
  base, listed in the report.
- Q: What does the `energy` control set? → A: every section's energy, set to the setting value (0, 0.25, 0.5, 0.75, 1).
  Complexity is applied through the wizard dial with Creativity held at 0.5.
- Q: When is a control `weak` rather than `inert`? → A: see the session of 2026-12-25.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each steering control moves its target (Priority: P1)

A developer, or a reviewer of the controls, runs the sweep. For each control in the control table, it reports the median
Spearman rho between the setting and notes per bar for each preset, and says whether the control is `responsive`, that is,
whether a higher setting makes the music busier.

**Why this priority**: a control whose effect is not measured cannot be described honestly to the musician.

**Independent Test**: run the sweep on the shipped design and read the per-control verdicts.

**Acceptance Scenarios**:

1. **Given** the Complexity dial, with 5 settings (0, 0.25, 0.5, 0.75, 1), 8 seeds and 3 genre presets, all offline, **When**
   the sweep runs, **Then** each preset has the median rho of its 8 cells between the setting and notes per bar, and a verdict.
   The control is `responsive` when every preset reaches 0.8; otherwise the report names the preset that does not.
2. **Given** the same sweep with the settings shuffled against the songs (the shuffled-setting fixture), **When** it is scored,
   **Then** no preset is `responsive`. The threshold is therefore not met by chance.
3. **Given** any control, **When** the sweep runs twice, **Then** the report bytes are identical.

---

### User Story 2 - Inert controls and leaking controls are caught (Priority: P1)

The sweep fails a control that does nothing, and a control that moves a field it must not touch.

**Why this priority**: both asks require the planted failures to be caught.

**Independent Test**: planted controls, used only by the test: one that changes nothing, ones that move a field they must not touch, and
one whose songs cannot be made.

**Acceptance Scenarios**:

1. **Given** a planted control that changes nothing in the request, **When** it is swept, **Then** its verdict is `inert`: every
   cell has the same target value at every setting. The sweep exits with a failure status.
2. **Given** a planted control that also adds an accelerando, so that the tempo at the first bar stays the same, **When** it is swept, **Then** its verdict is `off_target`. It names
   the field (tempo) and the settings where it moved, and the sweep exits with a failure status.
3. **Given** the shipped controls, **When** they are swept, **Then** the key, every tempo and metre change with its position,
   and the number, labels and bars of the sections are identical across the 5 settings in every cell.

### Edge Cases

- A control whose target is constant at every setting in some cells but not in others: such a cell counts as rho 0. Left out, a
  control that works for one seed in eight would look perfect.
- A control with a stepped (non-monotone) effect, such as Creativity: it is not in the control table until research gives it a
  target observable (Assumptions). The report lists it under `not_swept` with the reason.
- Generation failure in one cell: the cell is `unavailable`, is counted, names the reason and enters no median. It is
  never read as "no change". A preset with fewer than half of its cells available is `undetermined`.
- An off-target field that differs between two songs of a cell is reported also when a third song of that cell failed.
- Stored projects are not touched. The sweep makes new songs in memory only and writes nothing unless `--out` is given.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A control table MUST list each swept control with:
  - its id;
  - how a setting is applied to a compose request;
  - its target observable and the expected sign;
  - its off-target fields.

  The shipped table holds `complexity` (the MG-2791 dial) and the request's section `energy`. The expected sign of both is positive: a
  higher setting is expected to give more notes per bar.
- **FR-002**: `studio lab sweep [--control ID] [--settings 5] [--seeds 8] [--presets P1,P2,P3]` MUST:
  - make each song offline, with the native engine only;
  - compute the target observable and the off-target fields of every song;
  - report, per control: the verdict with the presets it is named for; per preset the median rho, the available cells and the
    verdict (`off_target`, `undetermined`, `inert`, `reversed`, `weak` or `responsive`); per cell the target and the loudness at
    each setting; and for off_target the field, preset, seed and settings that moved.

  The default design is 5 x 8 x 3, with the presets named in the plan.
- **FR-003**: The verdicts, their order and the threshold of 0.8 MUST be those of the session of 2026-12-25. `off_target` means
  any off-target field differs between settings in any cell. It takes precedence over the other verdicts.
- **FR-004**: The exit code MUST be 0 when every swept control is `responsive`, and 5 (validation) otherwise. The report is
  given in both cases. An unknown control or preset, a preset given twice, fewer than 3 or
  more than 21 settings, fewer than 1 or more than 100 seeds, or an existing `--out` file exits 2 (usage) with no report, before
  any song is made.
- **FR-005**: The target observable of both shipped controls is notes per bar, and loudness is reported beside it, as defined in
  the session of 2026-12-25. Both are fields of the sweep report. They are not metric registry rows (decision 325), and no metric
  read by the CHART changes meaning.
- **FR-006**: No provider call, no network and no spend. The core part stays Qt-free. Repeated runs are byte-identical.

### Key Entities

- **Control entry**: id, apply rule, target observable, sign, off-target fields.
- **Sweep report**: schema `mg.lab.sweep/1`, the design (settings, seeds, presets), per control: verdict, named presets, presets,
  cells, moved; `not_swept`, `pass` and the same as text lines.

## Success Criteria *(mandatory)*

- **SC-001**: On the 5 x 8 x 3 design every control of the shipped table has a verdict for each of the three presets, and the
  test pins the six verdicts that were found (AC-1, AC-2). A verdict other than `responsive` goes to research with the report.
- **SC-002**: The planted fixtures are caught: shuffled settings are not responsive, the control that does nothing is `inert`, and
  the accelerando control is `off_target`.
- **SC-003**: Two runs give the same bytes, and the sweep's 120 songs per control are made with no outbound connection.

## Assumptions

- Notes per bar is the target by research's sentence of 2026-12-25. Promoting it to a registered metric, or giving Creativity a
  target, needs a research or owner ruling (decision 325). Until then, Creativity stays out of the table.
- Estimate: about 3 h. Proposed splits:
  - MG-3362 (core sweep and CLI);
  - MG-3362b (showing the measured effect in the wizard's tooltips, a GUI split for the studio window slot).
- A committed sweep report is not part of this feature. The report is printed or written to `--out` only.
