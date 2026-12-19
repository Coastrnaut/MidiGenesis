# Feature Specification: MG-2024 Sections sharing a label share material

**Feature Branch**: `feat/g017-evaluation` (spec folder `2024-mg-2024-evaluation-form-and-tension-system-create-part-3`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: Ledger acceptance of MG-2024 (AC-3): "Sections sharing a label share material by construction. Test generators.label_material_reuse [fail: Two chorus sections get different material.]"

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: no blocking questions); each answer is the recommended default, recorded as a reversible decision.

- Q: When the last section of the song shares a label with an earlier one, does it keep the first section's chords even though the song would normally end on its own closing cadence? → A: Yes; a sharing section takes the first section's chords unchanged, so a song ending on a shared chorus ends with that chorus's cadence.
- Q: Are humanized timing and groove also identical in the sharing sections? → A: Yes; sharing is applied after groove and humanization, so even the small timing and velocity variations repeat exactly.
- Q: Which surfaces offer the setting in this feature? → A: The generate request only (every surface that builds one can set it); no CLI flag, MCP field or studio control is added here.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choruses that come back as the same chorus (Priority: P1)

When the song generator builds a song whose form repeats a section (for example chorus1, chorus2, chorus3), the person can ask that sections sharing a label share their material, so the chorus returns as the same chorus instead of three unrelated passages.

**Why this priority**: This is the acceptance. Two chorus sections with different material is the named failure.

**Independent Test**: A pop-form song (verse1, chorus1, verse2, chorus2, bridge, chorus3) is generated with the setting on for several seeds: every chorus has the same chords and, in every track, the same notes at the same positions within the section; the same holds for verse1 and verse2. With the setting off, the same seeds give choruses that differ (the test is not vacuous).

**Acceptance Scenarios**:

1. **Given** the setting is on and the form has sections sharing a label with the same length, **When** the song is generated, **Then** each later such section has exactly the first one's chords and, in every track, exactly its notes (pitch, velocity, length, position within the section).
2. **Given** the setting is off, **When** the song is generated, **Then** the song is exactly the one generated today (byte-identical).
3. **Given** the setting is on, **When** the song is generated, **Then** the generation report names every section that shares material and the section it shares with.

---

### User Story 2 - Sections that cannot share are named, not forced (Priority: P2)

A section sharing a label but not its length (or its declared energy or tension, or its part list in an arrangement template) cannot carry the same material; the person sees which section was not shared and why.

**Acceptance Scenarios**:

1. **Given** chorus1 of 16 bars and chorus2 of 8 bars, **When** the song is generated with the setting on, **Then** chorus2 keeps its own material and the report says it was not shared because its length differs.
2. **Given** a final-chorus key lift is also asked, **When** the song is generated, **Then** the shared material is placed first and the lift then moves the final chorus, as the lift always does; the report says so.

### Edge Cases

- A label used once: nothing to share; no note.
- Three or more sections sharing a label: each later one shares with the first of them that it matches.
- Sections with different labels are never shared, even if their lengths match (verse and chorus stay distinct).
- Notes that ring past the end of the first section are copied with the same length, so the copy rings into the next section exactly as the original does.
- A lyric (one note per syllable on the first verse) is applied after sharing, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song generator offers an opt-in setting "sections sharing a label share material", off by default.
- **FR-002**: A section's label for this purpose is its section label without a trailing number (chorus1, chorus2 → chorus), which is the section type the form already derives; an explicit section uses its declared type.
- **FR-003**: With the setting on, a later section shares with the first earlier section of the same label whose bar count, energy, declared tension and (with an arrangement template) part list are equal; otherwise it keeps its own material and the report names the reason.
- **FR-004**: A sharing section has the first section's chords (same chord symbols, roman numerals and durations at the same positions within the section), also when it is the last section.
- **FR-005**: A sharing section has, in every track, exactly the notes that track has in the first section, at the same offsets from the section start, after every other generation step (including groove and humanization) except the lyric and the final-chorus lift; its own notes are replaced.
- **FR-006**: With the setting off, the generated song is byte-identical to today's for every request.
- **FR-007**: The report lists one note per shared section ("section chorus2: shares chorus1's material (label chorus)") and one per unshared same-label section with its reason.
- **FR-008**: A saved song package records the setting when it is on (and only then), so the song regenerates identically; packages saved without it are unchanged.

### Key Entities

- **Section label (sharing key)**: the section type, plus the conditions of FR-003.
- **Shared section**: a later section whose chords and notes are copies of the first matching section's.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For seeds 1..5 of the pop form with the setting on, 100% of the notes and chords of chorus2 and chorus3 equal chorus1's (by offset within the section), and verse2's equal verse1's.
- **SC-002**: For the same seeds with the setting off, the output equals today's output and at least one chorus pair differs.
- **SC-003**: A 16-bar and an 8-bar chorus are not shared and the reason is reported.
- **SC-004**: The test `generators.label_material_reuse` passes.

## Assumptions

- "Material" is what the song is made of: its chords and every track's notes; tempo, meter, key and track setup are song-wide already.
- The setting belongs to the algorithmic song generator (the generate request); the MGL compiler, whose song text already states each section's material, is out of scope.
- No CLI flag or studio control is added in this feature; the setting is available to every surface that builds a generate request.
