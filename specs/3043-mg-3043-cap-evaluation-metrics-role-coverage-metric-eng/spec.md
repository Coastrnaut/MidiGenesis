# Feature Specification: MG-3043 A stray note is not counted as a part that plays

**Feature Branch**: `feat/spec-ahead-5` (spec folder `specs/3043-mg-3043-cap-evaluation-metrics-role-coverage-metric-eng`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-3043, capability evaluation-metrics, role coverage metric. AC-1: a single stray note does not count as full coverage; a planted run where it does must be rejected.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How many bars does the song have? → A: The song's own bar count (the end of its last section, or the bar of its last note's end when it has no sections), as the rest of the analysis counts it.
- Q: When does a part "sound" in a bar? → A: When one of its notes with a length above zero overlaps the bar (from the bar's start up to, not including, the next bar's start); notes of length zero sound nowhere and a part made only of them is "stray".
- Q: Is there a per-role line as well as per part? → A: Yes: each role with parts, in the score model's role order, with the state of its best part (playing, then stray, then silent), so a role whose only part is stray reads "stray".
- Q: What does "full" mean when the song has no parts? → A: No report is shown for a song without parts.
- Q: Does the song-wide instrumentation coverage appear in the report for comparison? → A: No; the report stands alone, and its about text says it is not that metric.

## Background

The song-wide instrumentation coverage counts a part as playing as soon as it has one note, so a 32-bar song whose fourth part has a single stray note reads as fully covered. That metric is read by the CHART, so its meaning stays as it is; a changed meaning would be a new metric version with a registry row, which needs a research or owner ruling. This feature adds a separate, read-only coverage report next to the song analysis that sorts each part into playing, stray or silent by the bars it sounds in, and says whether the song's coverage is full on that reading. Numbers only; no judgement and no score.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A stray note shows as stray (Priority: P1)

A person reads the coverage report of a 16-bar song with drums, bass and keys playing throughout and a lead part that has one note in bar 9, and sees the lead marked "stray" and the song's coverage marked as not full.

**Why this priority**: it is the whole ask.

**Independent Test**: the planted 16-bar song above.

**Acceptance Scenarios**:

1. **Given** the planted song, **When** the report is read, **Then** drums, bass and keys are "playing" (16 of 16 bars each), the lead is "stray" (1 of 16 bars) and coverage is "3 of 4 parts playing", not full.
2. **Given** the same song with the lead playing in bars 9-16, **When** read, **Then** the lead is "playing" (8 of 16 bars) and coverage is full (4 of 4).
3. **Given** a part with no notes, **When** read, **Then** it is "silent" and coverage is not full.
4. **Given** a pad part with one note held from bar 1 to bar 8, **When** read, **Then** it is "playing" (it sounds in 8 bars).

---

### Edge Cases

- A song of one bar: every part with notes is "playing".
- A part sounding in exactly 2 bars (a note crossing a bar line): "playing".
- Drum and percussion parts follow the same rule.
- Notes after the song's last bar (past the end of its last section) are not counted; a part whose notes all lie there is "stray" with 0 bars.
- Muted parts are read like the song-wide metric reads them (counted).
- Songs of every kind the analysis reads (project, MGL or MIDI file) are covered; nothing is written back.
- The full analysis listing (`--all`) is unchanged and does not show the report.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The normal analysis output MUST gain a coverage report when the song has at least one part (none for a song without parts); its about text says it is not the song-wide instrumentation coverage; it is not shown with the full listing; the song-wide metric values, the CHART, ranges and stored scores do not change.
- **FR-002**: For each part, in score order, the report MUST give the number of the song's bars in which the part sounds (a note longer than zero overlaps the bar), the song's bar count (the end of its last section, or of its last note when it has no sections), and a state: "playing" (sounds in at least 2 bars, or in the only bar of a one-bar song), "stray" (has notes but sounds in at most 1 bar of a longer song, including a part whose notes all have length zero) or "silent" (no notes).
- **FR-003**: The report MUST give the number of playing parts, the number of parts, and "full" true only when every part is playing; and for each role with parts, in the score model's role order, the state of its best part (playing before stray before silent).
- **FR-004**: The feature's test MUST reject a planted wrong report made from the real report of User Story 1 scenario 1 by setting the lead's state to "playing", the playing count to 4 and full to true (a single stray note counted as full coverage).

### Key Entities

- **Part coverage**: part name, role, bars sounded, song bars, state.
- **Song coverage**: playing parts, parts, full.
- **Role coverage**: role, parts, state of its best part.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the four planted cases of User Story 1, the state of every part and the full flag are right: 4 of 4 cases.
- **SC-002**: The planted wrong report of FR-004 is rejected.
- **SC-003**: The full listing and the song-wide metric values of the existing analysis tests are byte-identical.

## Assumptions

- The 2-bar rule is a reading rule for this report only; no metric uses it.
- Any change to arrangement.instrumentation_coverage (for example not counting stray parts) needs a research or owner ruling and is not planned here.
- GUI display goes to the studio window slot as a split (MG-3043-gui).
