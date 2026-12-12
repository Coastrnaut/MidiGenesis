# Feature Specification: Theme check verifies that tagged notes realise the theme

**Feature Branch**: `feat/b1000-metrics-2` (group MG-1253, MG-1264, MG-1270, MG-1233, MG-1234)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1270 (backlog group PG-46, source key R-IDEA-21204; nearest MG-615 and MG-617). Scope: the within-song
theme check verifies that notes tagged with the theme realise its intervals, and flags sections whose tagged notes do
not. AC-1: a section whose tagged notes were re-pitched off the theme intervals is flagged and recurrence falls [pass:
planted song / fail: tag-presence count unchanged].

## Clarifications

### Session 2026-12-12

The run is autonomous: each question was answered with the recommended, reversible default.

- Q: Must the existing `longform.theme_recurrence` fall, or a new figure beside it? → A: A new figure beside it. The
  existing metric has recorded values that may not change.
- Q: How much of a section's tagged material must play the theme? → A: At least half of its tagged notes, so planned
  development of every second statement is not flagged.
- Q: Is a whole statement moved to another scale step still the theme? → A: Yes, the intervals decide.
- Q: Is the rhythm of the statement checked? → A: No, the scope names the intervals only.

## User Scenarios & Testing *(mandatory)*

The user is a person or agent who wants to know whether the theme really comes back, after edits that may have changed
the notes but kept their theme tag.

### User Story 1 - See where the theme is only a label (Priority: P1)

The existing recurrence figure counts a section as soon as it holds one note tagged with the theme. The check compares
the notes themselves and names the sections in which they no longer play the theme.

**Why this priority**: it is the feature (AC-1).

**Independent Test**: a three-section song that states a five-note theme in each section; then the same song with the
tagged notes of section 2 moved to other pitches, tags kept.

**Acceptance Scenarios**:

1. **Given** the untouched song, **When** the check runs, **Then** every section realises the theme, realised recurrence
   is 1 and there is no finding.
2. **Given** the song with section 2 re-pitched off the theme intervals, **When** the check runs, **Then** section 2 is
   flagged with `theme.not_realised` and realised recurrence falls to 2/3 (AC-1 pass), while the tag-based recurrence
   stays 1 (AC-1 planted failure: a tag count does not change).
3. **Given** the song with section 2 moved up by two scale steps as a whole, **When** the check runs, **Then** it still
   realises the theme: the intervals are kept.
4. **Given** a song whose theme is stated twice in a section and one statement is re-pitched, **When** the check runs,
   **Then** the section has a realised share of 0.5 and is not flagged; with both re-pitched it is.

### Edge Cases

- No recorded theme, no section, or no note tagged with a recorded theme: the result is "not checked" with a reason,
  never 0.
- A theme of one pitched note has no interval. It is listed as not checkable and flags nothing.
- A section cut shorter than the theme ends a statement early. The cut statement counts when at least the first three
  notes (or all but one, for a theme of fewer than four) are played as written.
- Two tagged notes at one onset on one track (octave doubling): the highest is compared.
- Rhythm is not compared: the check is about intervals. Augmented or shortened statements still realise the theme.
- Development turned on by the plan (inversion, retrograde, fragments) changes every second statement, so such sections
  keep a realised share near one half. A theme bent to the harmony by the plan may really leave its intervals and is then
  flagged; the finding is advice, not an error.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio analyze --all --json` MUST report a block `theme_check` with schema `mg.theme_check/1` that lists
  every recorded theme that tags at least one note.
- **FR-002**: The tagged notes of a theme MUST be read per track and section in onset order (positive duration, highest
  pitch per onset). Pitches MUST be read as scale steps of the song's key, as the theme itself is stored; a section that
  starts in another key MUST also be read in that key, and the reading with more realised notes counts.
- **FR-003**: A statement MUST be a run of tagged notes whose steps from its first note equal the theme's steps, for the
  whole theme, or for its beginning when the section's tagged notes of that track end there and at least min(3, n - 1)
  notes of an n-note theme (never fewer than 2) are played. Statements are taken from left to right without overlap.
- **FR-004**: Per theme and section with tagged notes the check MUST give `tagged_notes`, `realised_notes` (notes inside
  statements), `realised_share` and `realises_theme`, true when the share is at least 0.5.
- **FR-005**: A section with tagged notes whose share is below 0.5 MUST be flagged by an advisory finding
  `theme.not_realised` that uses the existing finding record and names the theme, the section and the tagged notes.
- **FR-006**: The check MUST give, for the main theme, `tagged_recurrence` (sections holding a tagged note / sections, the
  rule and value of `longform.theme_recurrence`) and `realised_recurrence` (sections realising the theme / sections). The
  main theme is chosen as that metric chooses it. When the main theme is not checkable, `realised_recurrence` is null.
- **FR-007**: The registered metric `longform.theme_recurrence` MUST keep its definition and values. No composite score,
  gate or default `analyze` output changes.
- **FR-008**: With nothing to check the block MUST have `checked` false and a `reason`.
- **FR-009**: The check MUST be read-only, deterministic, offline and Qt-free.

### Key Entities

- **Theme**: a recorded motif with its steps from the first note.
- **Statement**: a run of tagged notes that plays the theme's steps.
- **Section result**: tagged notes, realised notes, share and verdict for one theme in one section.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Re-pitching one of three sections lowers realised recurrence from 1 to 2/3 and flags exactly that section.
- **SC-002**: Tag-based recurrence is the same before and after the re-pitching.
- **SC-003**: A whole-section shift by scale steps flags nothing.

## Assumptions

- "Recurrence falls" is met by the check's own realised recurrence. Changing the frozen round 1 metric would change
  recorded values, which this work may not do; both figures stand side by side so the difference is visible.
- The half-share rule is a documented convention that keeps planned development unflagged; it is not calibrated.
