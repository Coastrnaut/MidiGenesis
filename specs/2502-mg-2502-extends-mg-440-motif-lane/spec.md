# Feature Specification: MG-2502 Extends MG-440 Motif lane (checked and skipped themes in the diagnose output)

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2502-mg-2502-extends-mg-440-motif-lane`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2502: Extends passed MG-440 Motif lane. AC-1 show which derived themes were checked and which were skipped (with the reason) in the diagnose output. Test backlog.r8_229.ac01 with a planted fault reverting to MG-440 behaviour."

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead, owner decisions 311 and 323): documented reversible defaults, not owner approvals.

- Q: Which diagnose output carries the motif check? → A: The `evaluate.diagnose` MCP tool (the only diagnose route; there is no CLI diagnose command), with a new optional boolean input `motif_check` (default false) and an optional `motif_check` object in the result; the required inputs and the default result are unchanged.
- Q: How is "an exact supported transformation of an earlier theme" decided for two stored definitions? → A: With the MG-440 relation rule applied to the later definition's scale steps and durations against the earlier definition, using the scale size of the key at the song start; the first matching earlier theme in song order is the source.
- Q: What is in the unknown counts of a checked theme? → A: One count per MG-440 unknown reason text that occurs among its occurrences; reasons with zero occurrences are omitted.
- Q: Is there a cap on listed themes? → A: No cap on entries; each text field is clipped to the diagnose tool's existing clip length, and the lineage text is shown as stored, clipped the same way.
- Q: What is the planted fault? → A: (changed 2026-12-31) A patch of the product, not a switch in the test: skipped themes are left out, as MG-440 leaves them out; case ac01 must then fail. Two more plants are in tasks.md (T010).

### Session 2026-12-31 (before the build)

- Q: Two stored themes with one id: which one do the notes belong to? → A: To the first, as in the MG-440 lane. The later one is skipped with
  a reason of its own, "an earlier theme has this id"; "no tagged notes" would be wrong, because notes with this id exist.
- Q: MG-440's relations include a fragment (the first notes of a theme). Is a short theme then derived from nearly every theme before it? →
  A: Any single note, and most pairs of notes, are such a fragment by chance. A shorter theme is called derived only when it has at least
  three notes; a theme as long as its source needs two.
- Q: Which scale size when the key's scale isn't known? → A: Seven steps; it only decides how a transposition is counted within the octave.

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
theme (its definition is the retrograde of the first) placed once (checked, 1 occurrence, 1 known), one stored but never placed (skipped: "no tagged
notes"), and one id used on notes but not stored (skipped: "motif not stored"). The diagnose output lists all four in
song order with those statuses.

**Acceptance Scenarios**:

1. **Given** the four-theme song, **When** the motif check is requested in the diagnose output, **Then** each theme appears once with status and count or reason as above.
2. **Given** a theme whose every occurrence has an unknown relation, **When** the motif check is requested, **Then** it is "checked" with 0 known and the unknown reasons counted by reason.
3. **Given** a song with no stored motifs and no tags, **When** the motif check is requested, **Then** the motif check is present and empty with the note "No stored motifs".
4. **Given** any song, **When** the diagnose output is requested without the motif check, **Then** the output is byte-identical to today's.
5. **Given** two stored themes with the id "A", the later one with the notes of the first, and one tagged placement of "A", **When** the
   motif check is requested, **Then** both are listed in song order: the first is "checked" with 1 occurrence, the second is "skipped" with
   "an earlier theme has this id" and derived from "A" as "original" (backlog.r8_229.ac01).
6. **Given** a four-note theme and three later themes that hold its first note, its first two notes and its first three notes, **When** the
   motif check is requested, **Then** only the three-note one is derived, as "fragment (first 3 of 4 notes)". **Given** a two-note theme that
   moves an earlier two-note theme along the scale, **When** the motif check is requested, **Then** it is derived from that one (backlog.r8_229.ac01).
7. **Given** a song with stored themes and tagged notes, **When** the motif check is made, **Then** the song's stored themes and notes are
   equal before and after, and nothing is stored (backlog.r8_229.ac01).

### Edge Cases

- A theme that matches two earlier themes: the first earlier theme in song order is named as its source and the other is listed under "also matches".
- A theme whose definition equals an earlier one exactly (relation "original"): derived with relation "original", so duplicates are visible.
- Two stored definitions with the same id: both are listed in song order; the later one is skipped with "an earlier theme has this id", and is
  reported as derived from the earlier one when its definition matches.
- A theme of one note, or a shorter theme of two notes: never called derived.
- Very long motif lists: all themes are listed (no cap), each line bounded in length as other diagnose fields are.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The motif check MUST list every stored motif in song order and then every referenced but unstored id in sorted order, one entry for each stored definition (so two for two definitions with one id) and one for each unstored id.
- **FR-002**: Each entry MUST carry status "checked" (occurrence count, known-relation count, unknown counts by reason) or "skipped" with one reason: "no tagged notes", "motif not stored" or "an earlier theme has this id".
- **FR-003**: Each entry MUST say whether the theme is derived, meaning its stored definition is an exact supported transformation (the MG-440 relations) of an earlier stored theme (a shorter theme, which is a fragment, needs three notes or more; a theme as long as its source needs two or more), and for a derived theme name that source theme and the relation in words.
- **FR-004**: The motif check appears in the diagnose output only when requested; without the request the output and its schema are unchanged.
- **FR-005**: The check is read-only: the song, its stored motifs, MG-440 lane text and every metric value and stored score are unchanged; no metric registry row is added; the CHART is not read or changed.
- **FR-006**: Stored songs replay unchanged: derivation is computed from stored definitions only, nothing new is stored, and a song saved before this feature gives the same check as one saved after.
- **FR-007**: The studio motif lane display of the same statuses is a split for the studio window slot.

### Key Entities

- **Theme check entry**: id, stored flag (whether the theme has a stored definition), derived flag, source id, relation in words and the ids that it also matches (derived only), status, occurrence count, known count, unknown counts by reason, skip reason, lineage text as stored.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the four-theme song 4 of 4 themes are listed with the planted statuses (backlog.r8_229.ac01).
- **SC-002**: With the planted fault (MG-440 behaviour: only themes with occurrences are reported, skips are silent) the check fails.
- **SC-003**: Diagnose output without the request is byte-identical to the current output on the existing fixtures.

- **SC-005**: The check changes nothing: the song's stored themes and notes are equal before and after it (backlog.r8_229.ac01). It takes only the song, so a song saved before this feature gives the same check, and it writes nothing (FR-005 and FR-006, by construction).
- **SC-004**: The theme check of a 200-bar song with 20 stored motifs finishes in under 50 ms on the Windows machine of record.

## Assumptions

- "Derived" is computed from the stored definitions because stored lineage does not name a source theme today (MGL compiles record `mgl theme NAME IDENTITY`); the lineage text is shown as stored.
- Offline, deterministic, Qt-free; no provider calls.

## Notes

- **Split (studio window slot)**: motif lane panel display.
- Recording the source theme in the lineage when MGL compiles a `FROM` theme would change stored compile outputs; it is not planned here and would need its own id.
