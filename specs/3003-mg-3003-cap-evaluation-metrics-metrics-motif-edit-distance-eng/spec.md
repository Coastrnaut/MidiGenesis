# Feature Specification: MG-3003 An intro figure is no longer taken for the theme

**Feature Branch**: `feat/spec-ahead-5`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3003 (capability evaluation-metrics, metrics.motif-edit-distance), AC-1: "intro figure no longer treated as theme"; a planted run where that does not hold must be rejected (review ask RR10-0050).

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which melody line does the report read when the person names one with `--melody-track`? → A: Always the melody line of the development metrics (the registry's line), so the report speaks about the same cells as `development.motif_edit_distance`; the report names the tracks of that line.
- Q: Does the report classify later cells (inversion, retrograde and so on) as the metrics do? → A: No. It gives the count of later cells, their mean edit distance to the theme (4 decimals) and the count of exact repeats of the theme's intervals; the classes stay with the metrics.
- Q: Are bars counted from 1 in the report? → A: Yes, as everywhere a person reads bars.
- Q: Does a trailing part of fewer than four intervals count as a later cell? → A: No; only full cells count, as in the development metrics.
- Q: Is the intro end the end of the section as stored, even if the intro's last note rings over it? → A: Yes: the theme cutting starts at the first note that starts at or after the stored end of the last leading intro section.

## Background

The development metrics measure how the melody line treats its opening motif: the line is cut into cells of four intervals, the first cell is taken as the motif, and every later cell is compared with it (`development.motif_edit_distance` is the mean edit distance). When a song opens with an intro figure, that figure becomes the "theme" and every real statement of the theme after the intro counts as a departure from it.

`development.motif_edit_distance` is a registered metric. The genre statistics and the range declaration that the CHART reads hold its values, so its meaning must not change here: a changed meaning would be a new version of the metric (a new registry row), which needs a research or owner ruling (decision 325). This feature therefore does not change the metric. It delivers the part that needs no ruling: a motif reference report that says where the metric's reference cell lies, flags when it lies in an intro, and names the first cell after the intro as the theme for the reader, with the distances measured against it, clearly marked as a report and not a metric.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See that the metric's reference is an intro figure (Priority: P1)

A person analysing a song that opens with an intro sees that the development metrics measure against a cell in the intro, and which bar that cell starts in.

**Why this priority**: without it a reader takes a high edit distance for weak development when the theme is in fact repeated faithfully after the intro.

**Independent Test**: a planted song with a 4-bar intro section whose figure differs from the theme that follows.

**Acceptance Scenarios**:

1. **Given** a song whose first section is an intro (bars 1-4) with its own figure, followed by a verse (bars 5-8) that plays a four-note theme four times, each time from the same pitch, and ends on that pitch (17 notes, so four full cells from bar 5), **When** it is analysed, **Then** the report says the metric's reference cell starts in bar 1 inside the intro.
2. **Given** a song without an intro section, **When** it is analysed, **Then** the report says the metric's reference cell is the theme and no intro flag is shown.

---

### User Story 2 - See the theme after the intro and the distances to it (Priority: P1)

The same person sees the first cell after the intro named as the theme, and the mean edit distance of the later cells to that theme together with how many later cells repeat it.

**Why this priority**: this is the reading the ask wants: the intro figure is not treated as the theme.

**Independent Test**: the planted song of story 1, whose verse states the theme four times exactly.

**Acceptance Scenarios**:

1. **Given** the planted song of story 1, **When** it is analysed, **Then** the report names the first cell of bar 5 as the theme, gives a mean edit distance of 0 to it for the three later statements, and counts three repeats.
2. **Given** the same song, **When** it is analysed, **Then** the raw value of `development.motif_edit_distance` equals the mean edit distance of the later cells to the opening cell (cell 0, in the intro), as the metric has always measured it (the listed value is it divided by 4), and the report says so.

---

### Edge Cases

- Several intro sections at the start (for example "intro" then "intro 2"): the theme is the first cell that starts after the last of them.
- An intro section that is not at the start (for example after a first verse): it is not skipped; only intro sections before the first non-intro section count.
- No sections: no intro is known, so the theme is the metric's reference cell.
- No full cell after the intro (the melody line ends in the intro, or fewer than 4 intervals follow it): the theme is unknown, with the reason "no full cell after the intro".
- No melody line or fewer than 4 intervals: no reference cell, reason "no full cell".
- A song or project stored before this feature analyses as before apart from the added report; every metric value is unchanged and `analyze --all` stays byte-identical.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST give the metric's reference cell: its first bar and whether it starts inside an intro section.
- **FR-002**: A section MUST count as an intro when its type is "intro" or its label starts with "intro" (case is ignored), and it lies before the first section that is not an intro.
- **FR-003**: When the reference cell starts in an intro, the report MUST cut the melody line again into cells of four intervals starting from its first note at or after the end of the last leading intro section, and name the first of these cells as the theme (the later cells are the following ones of this cutting); otherwise the theme MUST be the metric's reference cell.
- **FR-004**: For the theme the report MUST give its first bar, the number of later full cells, their mean edit distance to the theme (insert, delete or change of one interval each count 1), and how many of them repeat the theme's intervals exactly.
- **FR-005**: An unknown theme or reference MUST be shown as unknown with its reason ("no full cell", "no full cell after the intro"), never as a distance of 0.
- **FR-006**: The report MUST say in words that the registered development metrics still measure against the opening cell, and that changing them needs a research or owner ruling.
- **FR-007**: Metric values, the metric registry, stored scores, the genre statistics, the range declaration and every existing part of the analysis output MUST stay as they are; stored songs and projects MUST load and replay unchanged.
- **FR-008**: The report MUST appear in the song analysis (`midigenesis analyze`) as its own part and MUST NOT appear in `analyze --all`.
- **FR-009**: A planted report that names the intro figure as the theme when the song has a leading intro, or that gives a distance of 0 for an unknown theme, MUST be rejected by the feature's test.
- **FR-011**: The report MUST read the melody line of the development metrics, whatever `--melody-track` names, name the tracks of that line, count bars from 1, count only full cells, and round the mean distance to 4 decimals.
- **FR-010**: The report MUST be computed offline from the song alone: no provider call, no network and no spend.

### Key Entities

- **Motif reference report**: the reference cell, the intro flag, the theme and its distances, the note on the metric.
- **Cell**: four consecutive intervals of the melody line with the bar of its first note; the same cutting the development metrics use.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted song of story 1 the report flags the intro, names the theme at bar 5, and gives a mean distance of 0 with 3 repeats; for the song without an intro it names the reference cell as the theme.
- **SC-002**: Each planted wrong report (theme = intro figure in a song with a leading intro; distance 0 for an unknown theme) is rejected: 2 of 2.
- **SC-003**: Every metric value recorded for the existing fixtures is unchanged (the existing metric identity test passes unchanged) and `analyze --all` is byte-identical.

## Assumptions

- The melody line and the four-interval cells are those of the development metrics (MG-267), so the report and the metric speak about the same cells.
- Recognising an intro by section type or label is a convention; songs without sections get no intro flag. Imported files with no sections are therefore not helped; this is stated, not hidden.
- The report is not read by the CHART and is never a target or a gate.

## Notes

- **Needs research or owner ruling**: making `development.motif_edit_distance` (and the other development metrics that use cell 0) skip an intro is a change of meaning. Under the rules it would be a new `@2` metric, a registry row, which decision 325 does not allow without a ruling. Not planned here.
- Proposed split: none; the GUI showing the report (studio window slot) can follow as a split if wanted.
- Size: about 2 hours.
