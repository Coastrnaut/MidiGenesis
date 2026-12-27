# Feature Specification: Note-level revision compare (MG-1789)

**Feature Branch**: `feat/spec-ahead-9`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1789 (CAP-0301 part 2; part 1 is MG-1788; nearest MG-498 before/after note diff). AC-2: comparing two revisions
lists the changed notes exactly: a one-note change lists one note, and bars that did not change match with note F1 1.0. Test
`backlog.cap_0301.ac02_revision_note_diff_exact` (fail: the compare lists whole bars or extra notes). AC-3 is merged into AC-2.

Context found in the code (2026-12-22): `studio branch diff --from REF [--to REF]` compares two versions by stable identity but
prints only counts (notes added, removed, modified, moved) and a summary line. The labelled note list exists for candidates
(MG-498) and for the window's diff panel, not for two revisions on the command line.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run, no owner question).

- Q: Does the compare read two stored revisions or two exported files? → A: Two stored revisions of the song (the score each
  revision holds); exported files are already compared by `studio smf diff --what notes --events` (MG-3334) and are out of scope.
- Q: What is the option called and on which command? → A: `--notes` on `studio branch diff`, the existing version compare.
- Q: How is F1 printed? → A: Rounded to 6 decimals as the existing note F1 of `studio smf diff`; an unchanged bar is exactly 1.0
  because its matched count equals both note counts.

### Session 2026-12-23

- Q: Which revision is the older side, and how are bars counted when the older song is longer (independent reader
  aa4d)? → A: The `--from` revision is the older side and `--to` the newer; bars are counted on the `--to` time map, and
  when the `--from` song is longer its extra bars are listed too, counted on its own time map and compared against no
  notes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See exactly which notes changed between two revisions (Priority: P1)

An operator about to export a new revision of a delivered song asks which notes changed since the delivered revision. The
compare lists each added, removed and changed note once, with its track, bar, beat, pitch and the fields that changed, and
nothing else.

**Why this priority**: an operator who sees only counts, or whole bars, cannot tell a client what changed.

**Independent Test**: commit a revision that changes one note's pitch; comparing it with its parent lists exactly that one note.

**Acceptance Scenarios**:

1. **Given** revision B differs from A by one note's pitch, **When** the operator compares A with B with the note list asked
   for, **Then** exactly one entry is listed (kind `modified`, fields `pitch`, before and after values), and the counts are 0
   added, 0 removed, 1 modified, 0 moved.
2. **Given** B adds one note and removes another in a different bar, **When** compared, **Then** exactly two entries are listed.
3. **Given** A compared with itself, **When** compared, **Then** the list is empty and every bar has note F1 1.0.

### User Story 2 - Untouched bars are shown to match (Priority: P1)

The same compare reports, for every bar of the song, a note F1 between the two revisions' notes in that bar, so the operator can
see that every bar they did not edit is unchanged (F1 1.0) and which bars did change (F1 below 1.0).

**Why this priority**: it shows the change stayed local.

**Independent Test**: after the one-note change, every bar except the edited one has F1 exactly 1.0, and the edited bar is
below 1.0.

**Acceptance Scenarios**:

1. **Given** the one-note pitch change in bar 3 of an 8-bar song, **When** compared, **Then** bars 1-2 and 4-8 report F1 1.0
   and bar 3 reports F1 below 1.0.
2. **Given** a change of only velocity, **When** compared, **Then** the note is listed (fields `velocity`) and its bar keeps F1
   1.0, because F1 matches notes by track, onset and pitch (stated in the output).

### Edge Cases

- A bar empty in both revisions: F1 1.0 (nothing to match is a match), listed so the bar list covers the whole song.
- A bar empty in one revision only: F1 0.0.
- Revisions with different metres or lengths: `--from` is the older side and `--to` the newer; bars are counted on the `--to`
  time map. Bars past the `--from` song's end compare against no notes; when the `--from` song is longer, its extra bars are
  listed too, counted on its own time map and compared against no notes.
- A moved note (start or track changed) is listed once with kind `moved`, not as a removal plus an addition.
- An unknown revision reference: refused as today (`ws.diff.unknown`), nothing printed as a result.
- Without the new option, the command's output is byte-identical to today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The version compare (`studio branch diff`) MUST offer an option (`--notes`) that adds the list of changed notes: one entry per added, removed,
  modified or moved note (the four kinds the counts already use), with note id, kind, track, bar, beat, the changed fields and the before and after values.
- **FR-002**: The list MUST contain no entry for an unchanged note and exactly one entry per changed note.
- **FR-003**: With the option, the output MUST also give one row per bar (bar number, notes in each revision, matched, F1),
  where F1 matches notes by track, onset tick and pitch, counting repeated notes.
- **FR-004**: An unchanged bar MUST report F1 exactly 1.0; a bar empty in both MUST report 1.0.
- **FR-005**: The list and the counts MUST come from the same comparison, so they always agree.
- **FR-006**: Without the option, the output MUST be byte-identical to the current output.
- **FR-007**: The compare MUST only read: no commit, no file written, no provider contacted.

### Key Entities

- **Changed note entry**: note id, kind (added, removed, modified, moved), track, bar, beat, changed fields, before, after.
- **Bar match row**: bar, notes in the older revision, notes in the newer revision, matched, F1.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A one-note change lists exactly 1 entry; a two-note change exactly 2.
- **SC-002**: In the one-note fixture, 7 of 8 bars report F1 1.0 and the edited bar below 1.0.
- **SC-003**: A self-compare lists 0 entries and all bars F1 1.0.
- **SC-004**: The output without the option is unchanged byte for byte.

## Assumptions

- "Revision" means any version reference the compare already accepts (revision id, branch, named version).
- The F1 here is a per-bar check printed by the compare, not a metric registry row (decision 325): no metric is added.
- The operator surface is the studio command line (and the MCP and window surfaces that already call the same command); the
  window panel (MG-498) is unchanged.
- Stored projects and songs are read only and replay unchanged.
