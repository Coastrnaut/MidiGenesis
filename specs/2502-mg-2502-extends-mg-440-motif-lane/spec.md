# Feature Specification: MG-2502 Extends MG-440 Motif lane (checked and skipped themes in the diagnose output)

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2502-mg-2502-extends-mg-440-motif-lane`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2502: Extends passed MG-440 Motif lane. AC-1 show which derived themes were checked and which were skipped (with the reason) in the diagnose output. Test backlog.r8_229.ac01 with a planted fault reverting to MG-440 behaviour."

## User Scenarios & Testing *(mandatory)*

MG-440 lists the stored motifs of a song and where they occur. When a song states themes and derives others from
them (for example an answer that transposes and reverses a written motif), a reviewer reading the diagnose output
cannot tell which of those themes were actually checked against the notes and which were left out, so a silent gap
looks like a clean result.

### User Story 1 - Every theme is reported as checked or skipped (Priority: P1)

A reviewer asks the diagnose route for the motif check of a song. For every stored motif, and every motif id the notes
refer to, the output says "checked" with the number of occurrences and how many have a known relation, or "skipped"
with one reason from a fixed list.

**Why this priority**: AC-1 and the only story; an unreported skip reads as a pass.

**Independent Test**: a song with four themes: one placed and matching (checked, 2 occurrences, 2 known), one derived
theme placed only as a retrograde (checked, 1 occurrence, 1 known), one stored but never placed (skipped: "no tagged
notes"), and one id used on notes but not stored (skipped: "motif not stored"). The diagnose output lists all four in
song order with those statuses.

**Acceptance Scenarios**:

1. **Given** the four-theme song, **When** the motif check is requested in the diagnose output, **Then** each theme appears once with status and count or reason as above.
2. **Given** a theme whose every occurrence has an unknown relation, **Then** it is "checked" with 0 known and the unknown reasons counted by reason.
3. **Given** a song with no stored motifs and no tags, **Then** the motif check is present and empty with the note "No stored motifs".
4. **Given** a diagnose request without the motif check, **Then** the output is byte-identical to today's.

### Edge Cases

- A theme marked derived (its stored lineage names a source theme) whose source is not stored: still checked against its own definition; the missing source is reported as a note, not a skip.
- Duplicate motif ids: first stored definition wins, as in MG-440.
- Very long motif lists: all themes are listed (no cap), each line bounded in length as other diagnose fields are.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The motif check MUST list every stored motif in song order and then every referenced but unstored id in sorted order, each exactly once.
- **FR-002**: Each entry MUST carry status "checked" (occurrence count, known-relation count, unknown counts by reason) or "skipped" with one reason: "no tagged notes" or "motif not stored".
- **FR-003**: Each entry MUST say whether the theme is derived (stored lineage names a source theme) or a source theme, and for a derived theme name the source and whether it is stored.
- **FR-004**: The motif check appears in the diagnose output only when requested; without the request the output and its schema are unchanged.
- **FR-005**: The check is read-only: the song, its stored motifs, MG-440 lane text and every metric value and stored score are unchanged; no metric registry row is added; the CHART is not read or changed.
- **FR-006**: Stored songs whose motifs carry lineage without a source name take the old route: they are treated as source themes.
- **FR-007**: The studio motif lane display of the same statuses is a split for the studio window slot.

### Key Entities

- **Theme check entry**: id, derived flag, source id and source-stored flag (derived only), status, occurrence count, known count, unknown counts by reason, skip reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the four-theme song 4 of 4 themes are listed with the planted statuses (backlog.r8_229.ac01).
- **SC-002**: With the planted fault (MG-440 behaviour: only themes with occurrences are reported, skips are silent) the check fails.
- **SC-003**: Diagnose output without the request is byte-identical to the current output on the existing fixtures.

## Assumptions

- "Derived" is read from the stored motif lineage; a project compiled from MGL records `mgl theme NAME IDENTITY` and carries no source name today, so such themes are reported as source themes until a later feature records the source (no stored lineage is rewritten here).
- Offline, deterministic, Qt-free; no provider calls.

## Notes

- **Split (studio window slot)**: motif lane panel display.
- Recording the source theme in the lineage when MGL compiles a `FROM` theme would change stored compile outputs; it is not planned here and would need its own id.
