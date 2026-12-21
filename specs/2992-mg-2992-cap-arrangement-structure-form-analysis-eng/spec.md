# Feature Specification: Section labels and the boundaries the notes show (MG-2992)

**Feature Branch**: `feat/g-reports`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-2992: "New capability arrangement-structure: form-analysis. Each section shows plan label and note-derived boundary or unknown; planted run where it does not (test must reject)." The ledger states this sentence three times (AC-1, AC-2 and AC-3, from three source rows); it is one requirement here and covers all three.

## Clarifications

### Session 2026-12-21

Decided with documented defaults under the standing rule for autonomous work.

- Q: What does a section show when the change in the notes is 2 or more bars away from its start? â†’ A: "unknown"; the change itself is listed among the changes that no section names (FR-004, FR-006).
- Q: What is the boundary of the first section, before which there is nothing to compare? â†’ A: The first bar in which a note sounds, when it is at most 1 bar from the planned start; otherwise "unknown" (Edge Cases).
- Q: Can a song without a stored plan be reported? â†’ A: Yes. The label is the name the song keeps for the section, and the report says whether the names came from a plan (Assumptions).
- Q: Does a muted part count for the changes? â†’ A: No. Muted parts do not sound, so they are left out (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See whether the music really changes where a section starts (Priority: P1)

A musician has a song with named sections (Intro, Verse, Chorus). The names are only labels: the music may change
somewhere else, or not at all. They run `studio song sections` and see, for every section, its label, where the plan says
it starts, and the bar where the notes themselves change. When the notes show no change near the planned start, the report
says "unknown" with a reason and never repeats the planned bar as if it had been heard.

**Why this priority**: It is the whole acceptance.

**Independent Test**: Take a song whose verse and chorus clearly differ from bar 9: the chorus shows its label and bar 9
found in the notes. Move the label to bar 13 without touching the notes: the chorus shows "unknown", and bar 9 is listed
as a change that no section names.

**Acceptance Scenarios**:

1. **Given** a song whose notes change where its sections start, **When** the musician runs the report, **Then** each section has its label, its planned first bar and length, and the bar found in the notes with its distance from the plan.
2. **Given** a song that repeats the same bar under two section names, **When** the report runs, **Then** the second section's boundary is "unknown" with the reason that the notes do not change there.
3. **Given** a section whose label starts 4 bars away from the change in the notes, **When** the report runs, **Then** its boundary is "unknown" and the change is listed under the changes that no section names.
4. **Given** a report in which a section has no label, or shows a boundary that is not in the notes, or leaves the boundary empty without "unknown", **When** the report is checked against the song, **Then** it is rejected and the section is named.

### Edge Cases

- The song has no sections: the outcome is "no_sections", with the changes found in the notes still listed.
- The song has no notes: every boundary is "unknown" (reason: no notes).
- The first section: its boundary is the first bar in which a note sounds, when that is at most 1 bar from its planned start.
- Two sections are near the same change: the nearer one takes it (the earlier one on a tie); the other is "unknown". A change is never used twice.
- Fewer than 2 bars before or after a place: too little to compare, so "unknown", never a guess.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1, AC-2, AC-3): Every section of the song MUST be listed once, in order, with its plan label, its planned first bar and its length in bars.
- **FR-002** (AC-1, AC-2, AC-3): Every section MUST show a boundary that is either a bar found from the notes alone, with its distance in bars from the planned start, or the word "unknown" with a reason.
- **FR-003**: The boundary MUST be worked out without the labels, the plan, the markers or the metadata, and from the parts that are not muted: changing only the labels MUST leave the list of changes found in the notes the same.
- **FR-004**: A change in the notes MUST count for a section only when it is at most 1 bar from the planned start, and for at most one section.
- **FR-005**: The reasons for "unknown" MUST be: no notes in the song, or no change in the notes near the planned start.
- **FR-006**: Changes in the notes that no section names MUST be listed, so a missing section label is visible too.
- **FR-007** (oracle of AC-1, AC-2, AC-3): A report MUST be checkable against the song: a missing section, a missing or wrong label, a boundary that the notes do not have, and an empty boundary that is not "unknown" are rejected with the section named. The command checks its own report this way before it prints it.
- **FR-008**: The outcome MUST be "all_found", "some_unknown" or "no_sections".
- **FR-009**: The report MUST be available as the studio command `studio song sections`, read-only: it writes nothing and sends nothing. It states that it finds changes in the notes and is not a judgement of the form, and whether the labels came from a plan.

### Key Entities

- **Section line**: label, planned first bar, bars, boundary (a bar and its distance, or "unknown" and the reason).
- **Change in the notes**: a bar where the music before and after differs, found from the notes alone.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a song built with 3 clearly different sections, 3 of 3 boundaries are found at the exact bar (test `backlog.mg_2992.ac01_label_and_boundary`).
- **SC-002**: In a song that repeats one bar under 2 labels, 0 boundaries are claimed after the first section, and "unknown" is shown.
- **SC-003**: Moving or renaming the labels changes 0 of the changes found in the notes.
- **SC-004**: 4 of 4 planted false reports (section missing, label wrong, boundary invented, boundary empty) are rejected with the section named (test `backlog.mg_2992.ac01_false_report_refused`).

## Assumptions

- The plan label of a section is the name the song keeps for it, which the plan gave when the song was made from one; songs without a plan have the names the musician typed.
- The way to find changes is the one the studio already uses for a song file (`studio analyze form-score`) and for the section estimate of an import; this feature adds no new listening model and claims no accuracy on unseen music.
- What counts as a change: which parts play and how many notes each of them begins in a bar, compared with one another. A song with a single part therefore shows no change. Two sections with the same parts and the same number of notes but other chords or another melody show no change, so their boundary is "unknown"; the report says so in its note.
- The 1-bar limit is a fixed choice, so that a pickup or a one-bar fill before the change still counts.
