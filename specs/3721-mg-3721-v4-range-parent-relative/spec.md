# Feature Specification: v4 target check range gate is parent-relative

**Feature Branch**: `feat/mg-3716-3718-v4-gates`

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-3721. The v4 target check range gate becomes parent-relative (research chart2 §18.3,
owner decision 301). In `midigenesis target check V1 V4`, the v4 side's range gate fails only if the edit adds an
out-of-range note beyond the parent's in a lane or widens the parent's largest out-of-range margin in a lane; a fault
already in the parent never refuses an edit. The v1 side of the check and `target score` keep the absolute range
report. No graded, family or CHART score changes. AC-1 a parent out of range with an edit that adds none passes range;
AC-2 an edit adding one out-of-range note fails range; AC-3 an edit widening the parent margin fails range; AC-4 v1 165
rescore identical. Test analysis.fault_range_parent_relative."

## Background

The §9 rerun on the MG-3716 binary (chart2/s9-mg3716.md) found that the absolute playable-range gate refused 343 of
793 locked-genre parents already at C0, the identity rewrite, so every edit of those songs scored CHART 0 whatever it
did. Research ruled (research-chart2.md §18.3) that in the v4 target check the range gate must be parent-relative,
like the other §4 edit gates: an edit may not add an out-of-range note beyond the parent's and may not increase the
parent's largest margin in a lane, while a fault already in the parent does not refuse the edit. The owner approved
this as decision 301 (D3). It is an edit-gate fix: it changes no graded term, family or CHART formula, and `target
score` (one song, no parent) keeps reporting every out-of-range note.

## Clarifications

### Session 2026-12-19

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, recorded as a reversible lead
decision.

- Q: How are the parent's and child's lanes paired when two tracks share a name? → A: By track name; tracks with the same name are summed into one lane (count added, margin the larger), as the other edit gates key lanes by name.
- Q: How is a note's margin measured? → A: Semitones past the bound it breaks (low bound minus pitch below, pitch minus high bound above); a lane's margin is the largest over its out-of-range notes, whichever side.
- Q: Does an edit that keeps a lane's count and largest margin but moves a fault to another note or side pass? → A: Yes; the gate compares only the per-lane count and largest margin, so a same-size fault moved elsewhere in the lane is not new damage.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An edit of an out-of-range parent is judged on what it changes (Priority: P1)

Music edits a v1 song whose bass already dips below the bass range, re-voicing a keys lane, and runs `target check`.
The range gate passes because the edit added no out-of-range note and widened no margin.

**Why this priority**: without it 43 percent of corpus parents and a large share of v1 titles can never be improved.

**Independent Test**: a planted parent with one bass note below range; a child that changes only the keys lane passes
range; the parent row in the same report still reports the fault.

**Acceptance Scenarios**:

1. **Given** a parent with one out-of-range bass note, **When** the child keeps it and adds none, **Then** the v4 range
   row passes (AC-1) and the v1 range row still fails with count 1.
2. **Given** an in-range parent, **When** the child adds one note outside its lane's range, **Then** the v4 range row
   fails and names the lane (AC-2).
3. **Given** a parent whose bass is 2 semitones below range, **When** the child moves that note to 4 semitones below,
   **Then** the v4 range row fails with the lane, the parent margin and the child margin (AC-3).

### User Story 2 - Scores and single-song reports do not move (Priority: P1)

Research rescores the 165 v1 titles with `target score`; every result is byte-identical to the build before the change
(AC-4), because single-song range reporting is unchanged.

**Independent Test**: rescore the 165 v1 parents with the locked RnB file before and after; compare the reports.

### Edge Cases

- A lane present in the child but not in the parent: every out-of-range note of it counts as added (the lanes gate
  fails separately).
- A parent fault removed by the edit (note moved into range): passes; fewer faults never refuse.
- An edit that moves a parent fault inward (margin 4 to 2) but adds a new one elsewhere in the same lane with margin 1:
  the count in the lane rises, so it fails.
- Range not configured in the rules: the row stays not_measured, as before.
- Drum lanes are never range-checked, as before.
- A fault moved to another note or the other side of the range with the same lane count and no larger margin passes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In `target check`, the v4 song's range row MUST compare v4 with its parent lane by lane (lane = track
  name; tracks sharing a name are summed into one lane), using the same instrument bounds for both songs.
- **FR-002**: The v4 range row MUST fail when any lane of v4 has more out-of-range notes than the same lane of the
  parent (a lane absent from the parent counts 0).
- **FR-003**: The v4 range row MUST fail when any lane's largest out-of-range margin in v4 (semitones past the bound the
  note breaks, either side) exceeds that lane's largest margin in the parent (0 when the parent lane has none).
- **FR-004**: Otherwise the v4 range row MUST pass, even when v4 still contains out-of-range notes inherited from the
  parent.
- **FR-005**: The failing row's detail MUST list each failing lane with the parent and child out-of-range counts and
  largest margins.
- **FR-006**: The v1 row of `target check`, `target score`, and the located `faults` list of both songs MUST keep the
  absolute range count and fault lines unchanged.
- **FR-007**: No graded term, family score, GRADED value or CHART formula MUST change; only the v4 range gate row of a
  check changes.
- **FR-008**: `editGates` (the gate set callable by the §9 harness) MUST apply the same parent-relative range row.
- **FR-009**: The range row's code stays `chart.gate.range`; the report schema id `mg.target.check/1` is unchanged, only
  the v4 row's detail becomes the list of failing lanes (FR-005).

### Key Entities

- **Lane range summary**: per lane, the number of out-of-range notes and the largest margin in semitones, for one song
  under one set of bounds.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted cases of AC-1, AC-2 and AC-3 give pass, fail and fail on the v4 range row
  (analysis.fault_range_parent_relative).
- **SC-002**: This feature alone leaves every `target score` report byte-identical (AC-4): the 165 v1 parents rescored
  with the locked RnB file on a build with MG-3721 and without MG-3722 match the lock's v1-check-songs.json values. The
  combined §9 rerun reports the v1 165 before and after all branch changes together (MG-3722 moves bounds on purpose).
- **SC-003**: In the combined §9 rerun, no C0 identity rewrite is refused by the range gate.

## Assumptions

- The parent is the v1 song of the check, or for the §9 harness the pre-edit file (amendment 1 item 3).
- Bounds come from the shared range lookup that MG-3722 corrects; this feature only changes how the v4 row compares
  them, so it is independent of the bound values.
- Evidence: the test log of analysis.fault_range_parent_relative and the combined §9 report in
  MidiGenesis-tmp/chart2/s9-remedy-<sha>.md; nothing per title is committed.
- Offline, deterministic and Qt-free as the rest of the target check; no provider, network or write path changes.
