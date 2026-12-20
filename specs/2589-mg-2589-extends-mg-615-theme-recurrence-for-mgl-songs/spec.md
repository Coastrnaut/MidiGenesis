# Feature Specification: Within-section and cross-section theme recurrence (MG-2589, extends MG-615)

**Feature Branch**: `feat/g-mgl-extends`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-2589 (extends passed MG-615, theme recurrence for MGL songs; rule-8 addition, source R8-316). AC-1: separate within-section from cross-section motif recurrence in the motif-recurrence report. Test backlog.r8_316.ac01." Lead brief scope: AC-1 only; ACs 2-6 of the ledger record stay open.

## Clarifications

### Session 2026-12-20

- Q: Does a section count toward cross-section returns when its tagged notes hold a statement but fall below the realised share (it has a theme.not_realised finding)? → A: Yes; returns and repeats count statements found in the tagged notes, independent of the realised-share threshold, so the two values stay a count of what is played.
- Q: Are statements looked for in untagged notes too? → A: No; as today only notes tagged with the theme are read (untagged detection is AC-2, out of scope).
- Q: Does the text or JSON of any other output (album export, metrics) change besides the added theme-check fields? → A: Only the added fields inside the embedded theme check; nothing else changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Tell a repeated hook from a returning theme (Priority: P1)

A writer (a person, Claude or Qwen) reads the theme check of a song (the motif-recurrence report, `mg.theme_check/1`, also embedded in the studio album export). Today it says in how many sections a theme is tagged and realised. It cannot tell a theme played four times inside one chorus from a theme that comes back once in each of four sections. After this feature, the report gives the two separately for every theme and for the main theme: how many extra statements repeat inside a section (within-section recurrence) and in how many later sections the theme returns (cross-section recurrence).

**Why this priority**: It is the whole of AC-1; a song whose hook only loops inside the chorus and a song whose theme returns across the form are different forms, and the writer needs to see which one it made.

**Independent Test**: Two planted songs with one theme each: song A plays the theme four times in one section of four; song B plays it once in each of the four sections. The report gives A: 3 within-section repeats, 0 cross-section returns; B: 0 within-section repeats, 3 cross-section returns (test `backlog.r8_316.ac01`).

**Acceptance Scenarios**:

1. **Given** song A (four statements in section 1 only, four sections), **When** the theme check runs, **Then** the theme reports 3 within-section repeats, 1 section with repeats, 0 cross-section returns and a cross-section return share of 0.
2. **Given** song B (one statement in each of four sections), **When** the theme check runs, **Then** the theme reports 0 within-section repeats and 3 cross-section returns, with a cross-section return share of 1 (3 of the 3 sections after the first).
3. **Given** either song, **When** the report is written as JSON, **Then** the main theme's two values appear at the top level as well, and every field the report had before keeps its value.
4. **Given** the report code with this feature reverted (MG-1270/MG-615 behaviour), **When** the test runs, **Then** it fails because the separated values are absent.

### Edge Cases

- A theme of fewer than two notes is not checkable: its recurrence values are absent (JSON null), as its realised values are today.
- A section whose tagged notes hold no statement neither repeats nor returns; a section with statements counts even when it is below the realised share; a cut-off statement at the section end counts as a statement exactly as today.
- A song with one section has no later section: the cross-section return share is null, the count is 0.
- A song with no tagged notes or no sections: nothing is checked, as today; the new top-level values are null.
- The metric longform.theme_recurrence and every other metric are unchanged (decision 325: no CHART-read metric changes).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every checkable theme the report MUST give: within-section repeats (over the sections holding the theme, the sum of statements beyond the first in that section), the number of sections with repeats (two or more statements), cross-section returns (sections holding at least one statement, minus one; 0 when none) and the cross-section return share (returns divided by the song's sections minus one; null for a one-section song).
- **FR-002**: Every section entry of a theme MUST give its own within-section repeats (statements beyond the first, never below 0).
- **FR-003**: The report MUST give the main theme's within-section repeats and cross-section returns at the top level (null when nothing is checked or the main theme is not checkable).
- **FR-004**: Statements MUST be counted exactly as the existing check counts them (the same interval match, local key and cut-off rule); no existing field, finding or the schema id `mg.theme_check/1` changes.
- **FR-005**: The metric longform.theme_recurrence and all other metric values MUST stay byte-identical.
- **FR-006**: The report stays read-only, deterministic, offline and free of the GUI toolkit.

### Key Entities

- **Within-section recurrence**: statements of a theme repeated inside one section after its first statement there.
- **Cross-section recurrence**: the theme's returns in further sections after the first section that plays it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the two planted songs the report gives (3 repeats, 0 returns) and (0 repeats, 3 returns): the two forms are told apart in 100% of runs (`backlog.r8_316.ac01`).
- **SC-002**: The existing theme check test and the metric outputs are unchanged (the existing MG-1270 test passes unchanged).
- **SC-003**: Two runs on the same song give byte-identical reports.

## Assumptions

- "Motif-recurrence report" is the MG-1270 theme check (`mg.theme_check/1`), the per-theme, per-section recurrence report that the album export already embeds; the metric longform.theme_recurrence is CHART-read and is not touched.
- Adding fields to the JSON report is an additive change; readers ignore unknown fields, so the schema id stays.
- Out of scope (stay open on MG-2589): AC-2 theme return detected from notes without tags, AC-3 manual hook marking, AC-4 realised-interval theme metric, AC-5 declared-hook recurrence metric, AC-6 untagged imported MIDI.
