# Feature Specification: The form-template preview names what the song keeps, its preset first (MG-2394, extends MG-244)

**Feature Branch**: `feat/g-mgl-extends`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-2394 (extends passed MG-244 algorithmic form; rule-8 addition, source R8-121). AC-1: preview template feature kept preset @ template-preview. Test backlog.r8_121.ac01 [fails when MG-244 behaviour is reverted]."

## Clarifications

### Session 2026-12-20

- Q: How is the key written in the kept line? → A: The tonic as a note name with sharps (C, C#, D, ... B) and the song's scale name as stored (for example "D minor", "F# dorian").
- Q: Where does the kept line go in the preview? → A: Directly after the first line (the template, bar count and minutes), before the section list, so it is read first.
- Q: How is the tempo rounded? → A: To the nearest whole BPM, as the template summary already rounds its nominal tempo.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See that a form template keeps my song's preset (Priority: P1)

A writer has a song made from a preset (for example funk or rock) and previews it against a form template, such as the rondo, passacaglia or arch forms that MG-244 brought (classical_rondo, classical_theme_variations, exp_arch_palindrome, classical_sonata_allegro, classical_passacaglia) or any other arrangement template. Today the preview lists the new sections and where their material comes from, but it does not say which features of the song the alternative keeps. The writer cannot tell whether choosing a classical form throws away the song's preset or its sound. After this feature the preview has one "Kept from the song" line naming the preset, the key, the tempo, the metre and the instruments of the song, and the stored alternative really carries the same preset.

**Why this priority**: It is the whole of AC-1.

**Independent Test**: A planted song with preset "funk", key D minor, 100 BPM, 4/4 and three tracks with programs is adapted to classical_rondo; the preview text contains the kept line with each of those values, and the alternative's preset equals the song's (test `backlog.r8_121.ac01`).

**Acceptance Scenarios**:

1. **Given** the planted funk song, **When** it is previewed against classical_rondo, **Then** the preview contains "Kept from the song: preset funk, key D minor, tempo 100 BPM, metre 4/4, instruments of 3 tracks".
2. **Given** the same preview, **When** the alternative is inspected, **Then** its preset is "funk", its key, tempo, metre and track programs equal the song's.
3. **Given** a song with no preset, **When** it is previewed, **Then** the line says "preset none" and the rest as above.
4. **Given** a template written in another metre, **When** it is previewed, **Then** the kept line still names the song's metre (the existing metre notice stays).
5. **Given** the feature reverted to the MG-244/MG-442 state, **When** the test runs, **Then** it fails because the kept line is absent.

### Edge Cases

- The template's own nominal tempo and metre never replace the song's; the kept line names the song's values.
- A song whose tempo changes inside: the line names the starting tempo (tempo changes already travel with their sections and are noticed).
- A song with key changes: the line names the key at bar 1; key changes travel with their material as today.
- A song with one track reads "instruments of 1 track".
- Tracks without a program change count as instruments of the song all the same (the count is the number of tracks).
- The stored plan (`mgl.plan`) is still not carried; that existing notice stays and the kept line does not claim it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The template preview MUST contain one line "Kept from the song: preset P, key K, tempo T BPM, metre N/D, instruments of M tracks", where P is the song's preset or "none".
- **FR-002**: The adapted alternative MUST keep the song's preset, starting key, starting tempo, metre and each track's program; the preview line MUST state only what is kept.
- **FR-003**: The kept values MUST also be available as data of the adaptation (not only text), so the arrangement template panel and any later caller show the same values.
- **FR-004**: Every other part of the preview, the stored alternative and the lock rules MUST stay as today.
- **FR-005**: Deterministic, offline, free of the GUI toolkit in the shared core; the panel shows the core's text.

### Key Entities

- **Kept features**: preset (or none), key at bar 1, tempo at the start in BPM (rounded to a whole number), metre, number of tracks whose instruments stay.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted song and each of the five arrangement templates of the six MG-244 forms (classical_rondo, classical_theme_variations, exp_arch_palindrome, classical_sonata_allegro, and classical_passacaglia for both passacaglia and ground bass), the preview names preset, key, tempo, metre and instruments, and the alternative's preset equals the song's in 100% of cases (`backlog.r8_121.ac01`).
- **SC-002**: The existing arrangement template tests pass unchanged.
- **SC-003**: Two previews of the same song and template give identical text.

## Assumptions

- "Template preview" is the arrangement template preview (MG-442 adaptation text, shown by the arrangement template panel); the MG-244 forms reach writers through the classical form templates of the MG-251 catalogue.
- "Preset" is the song's recorded preset (the song metadata `preset`, set by generation from a preset).
- Only AC-1 exists on this record.
