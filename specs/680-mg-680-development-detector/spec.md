# Feature Specification: Development detector

**Feature Branch**: `feat/mg-680-development-detector`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-680 (R6-016), preamble S1. Development detector. Why: theme T7 (Plan-field realisation and seams); informs paper reasons C02-R2, C15-R2 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: Behaviour: development becomes detectable (C02-R2). Acceptance scenarios: Planted developments in fixtures are found by type; error rates are left to E04. Failure that must be detectable: Planted developments are not found at all. Any of these means not done."

**Ledger scope**: Detect developed (varied, transposed, re-rhythmed) motif occurrences, not only exact recurrence; report occurrence type. Acceptance: planted developments in fixtures are found by type; error rates are left to E04; `ctest --preset windows-msvc-release -R "^(core\.r6_development_detector)"` passes. Predecessors MG-644 (R6-001), MG-675 (R6-018, planted-transform suite and its golden planted set `tests/r6/transforms/labels`).

## Clarifications

### Session 2026-12-05

- Q: How are the detector thresholds set? → A: Fixed in code with a documented default (FR-004); calibrated by E04, not tuned here.
- Q: Which voices does the detector scan? → A: Top voice now; all voices via R6-019 (inner-voice plantings are out of scope in this feature's test).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find developed occurrences of a motif and name their type (Priority: P1)

An experiment runner (E04 detector calibration) or an agent reviewing a song gives the detector a song and a motif (the notes of a source passage of the song's top voice). The detector returns every place in the song's top voice where the motif recurs, exactly or developed, and for each place says how it was developed: exact, transposed, reharmonised, re-rhythmed, augmented or diminished, varied (embellished with added notes) or fragmented, together with its location (bar, beat, start and end tick, track) and the measured size of the change (semitones, rhythm ratio, number of added notes, number of motif notes kept).

**Why this priority**: The existing development metrics only see exact (transposed) recurrence of the opening cell; claim reason C02-R2 needs developed recurrence to be visible and typed.

**Independent Test**: Build small songs by hand that contain one motif and one occurrence of each development type at a known bar and check the reported type, location and size.

**Acceptance Scenarios**:

1. **Given** a song whose top voice repeats the motif unchanged at bar 5 over the same chords, **When** the detector runs with that motif, **Then** it reports an `exact` occurrence starting at bar 5 beat 1.
2. **Given** a song whose top voice holds the motif shifted by +5 semitones with the same rhythm at bar 5, **When** the detector runs, **Then** it reports a `transposed` occurrence at bar 5 with `semitones` = 5.
3. **Given** a song with the motif's pitches at bar 5 but a different rhythm that is not a constant stretch, **When** the detector runs, **Then** it reports a `re_rhythmed` occurrence at bar 5.
4. **Given** a song with the motif's pitches at bar 5 with every onset offset and duration scaled by 2, **When** the detector runs, **Then** it reports an `augmented` occurrence at bar 5 with ratio `2/1`.
4b. **Given** a song with the motif's pitches at bar 5 with every onset offset and duration scaled by 1/2, **When** the detector runs, **Then** it reports a `diminished` occurrence at bar 5 with ratio `1/2`.
5. **Given** a song with the motif at bar 5 with one added grace note before some motif notes, **When** the detector runs, **Then** it reports a `varied` occurrence at bar 5 with the number of added notes.
6. **Given** a song with only a contiguous part of the motif (at least two notes, fewer than all) at bar 5, **When** the detector runs, **Then** it reports a `fragmented` occurrence at bar 5 with the number of motif notes kept.
7. **Given** a song with the motif unchanged at bar 5 but different chords under it, **When** the detector runs, **Then** it reports a `reharmonised` occurrence at bar 5.
8. **Given** a song whose top voice never contains the motif in any of these forms, **When** the detector runs, **Then** it reports no occurrence other than the source passage itself.
9. **Given** a motif with fewer than three notes, or a song with no pitched track, **When** the detector runs, **Then** it refuses with a named error (`development.bad_motif`, `development.no_top_voice`) and reports nothing.

---

### User Story 2 - Planted developments of the frozen planted set are found by type (Priority: P1)

The R6-018 planted-transform set plants one developed occurrence per (song, transform, level) into the 24 frozen songs, with labels from construction. The detector, given only the label's source passage (never the planted location), must find each planted occurrence in the top voice at its labelled place with the type that matches the planted transform.

**Why this priority**: This is the ledger acceptance ("planted developments in fixtures are found by type") and the detectable failure ("planted developments are not found at all").

**Independent Test**: Regenerate each planted song from the golden labels, run the detector with the label's source notes and compare the reported occurrences with the label's occurrence and transform.

**Acceptance Scenarios**:

1. **Given** every planted (song, transform, level) of the golden set whose transform acts on the top voice (`transpose`, `re_rhythm`, `ornament`, `reharmonise`, `fragment`, `augment`), **When** the detector runs on the regenerated planted song with the label's source notes, **Then** it reports an occurrence in the labelled track whose start lies inside the labelled window and whose type is the one mapped from the transform (`transpose` -> `transposed`, `re_rhythm` -> `re_rhythmed`, `ornament` -> `varied`, `reharmonise` -> `reharmonised`, `fragment` -> `fragmented`, `augment` -> `augmented`), either as the occurrence's own type or as one of its listed `alternatives` (a weaker reading that lost the overlap resolution). Two construction coincidences, decided from the label and the notes alone, change the expected type: a `reharmonise` whose shifted chords equal the source's chords at every corresponding onset is expected as `exact`, and a `fragment` that, together with the unchanged notes around the window, rebuilds the complete source passage at one shift is expected as `exact` or `reharmonised` at the rebuilt start. The test prints both counts.
2. **Given** a planted `inner_voice` occurrence (planted below the top voice), **When** the detector runs, **Then** the test counts it as out of scope for the top-voice detector (all voices come with R6-019) and does not count it as found or missed.
3. **Given** a planted song in which the planted occurrence's notes have been deleted (negative control), **When** the detector runs, **Then** no occurrence starts inside the labelled window, so a detector that finds nothing, or a test that cannot tell, fails.
4. **Given** a refused planting in the golden set (`status: refused`), **When** the test runs, **Then** it is skipped and counted as refused (no positive exists).
5. **Given** the same song, motif and options run twice, **When** the reports are compared, **Then** they are byte-identical (deterministic).

### Edge Cases

- Several notes at one onset in the top voice: the top voice is the highest note per onset of the top-voice track.
- An occurrence that overlaps the source passage: only the source passage itself is reported there (marked as the source); partial matches inside the source window are not reported.
- Overlapping candidate occurrences: the one matching more motif notes wins, then the more specific type in the order exact, reharmonised, transposed, augmented/diminished, varied, re-rhythmed, fragmented, then the earlier start (an embellished occurrence explains a shifted onset better than a re-rhythm of equal length); the losing candidates are listed as `alternatives` of the occurrence that won (not of the source passage).
- A planted re-rhythm that happens to be a constant stretch is, by definition, an augmentation or diminution; the test reports any such case by name (none is expected in the frozen set).
- Drum and percussion tracks are never the top voice.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The detector MUST take a song and a motif (at least three notes, each with onset, duration and pitch) and scan the song's top voice (the first pitched Lead-role track, else the pitched track with the highest mean pitch, as in R6-018; highest note per onset).
- **FR-002**: The detector MUST report every occurrence with: `type` (one of `exact`, `reharmonised`, `transposed`, `augmented`, `diminished`, `re_rhythmed`, `varied`, `fragmented`), `track`, `track_id`, `bar`, `beat` (1-based), `bar_last`, `start_tick`, `end_tick`, `semitones`, `matched_notes`, `motif_notes`, and the type's size field (`ratio` for augmented/diminished, `added_notes` for varied, `kept_notes` and `motif_offset` for fragmented), whether the occurrence is the source passage itself (`source`), and `alternatives` (type, start_tick, end_tick, semitones, matched_notes of each overlapping candidate that lost the resolution).
- **FR-003**: Type definitions (pitch class of a match = all matched pitches shifted by one constant `semitones`): exact = same pitches, onset offsets and durations, same chords at every onset; reharmonised = as exact but a chord at some matched onset differs; transposed = same rhythm, `semitones` != 0; augmented/diminished = same intervals, onset offsets and the last duration scaled by one constant ratio num/den != 1 with den <= 4, within two ticks of integer rounding per onset and end (ratio > 1 augmented, < 1 diminished, between 1/4 and 4); re_rhythmed = same intervals, rhythm neither equal nor a constant stretch; varied = all motif notes in order with at least one and at most one added note before each motif note (a grace note ending at the first motif note and starting within a sixteenth before it also counts and starts the occurrence), each matched onset within a sixteenth of the motif's offset; fragmented = a contiguous run of at least two and fewer than all motif notes with the motif's intervals and rhythm.
- **FR-004**: Thresholds (minimum fragment notes 2, onset tolerance a sixteenth note, at most one added note per motif note, stretch ratio range 1/4..4 with denominator at most 4, two ticks rounding tolerance per onset and end) MUST be fixed in code with documented defaults and exposed as options; E04 calibrates them, this feature does not tune them.
- **FR-005**: Overlapping candidates MUST be resolved deterministically (more matched motif notes, then type order exact, reharmonised, transposed, augmented, diminished, varied, re_rhythmed, fragmented, then earlier start); each losing candidate is attached to the first kept occurrence it overlaps as an alternative (dropped when that is the source passage); the result list is ordered by start tick.
- **FR-006**: The detector MUST refuse a motif of fewer than three notes or more than 64 notes with `development.bad_motif` and a song with no pitched track with `development.no_top_voice` (core error codes of the function; no CLI command and no CLI exit code is added).
- **FR-007**: The report MUST be available as a JSON document with schema `midigenesis.r6.development_report.v1` (canonical, sorted keys) and identical bytes on reruns.
- **FR-008**: The test `core.r6_development_detector` MUST use the MG-675 golden planted set (`tests/r6/transforms/labels`) and the planting library to regenerate each planted song (checking its `output_sha256`), never a second generator, and MUST check every top-voice planting is found by type at its location, inner-voice plantings counted out of scope, refusals skipped, and the deleted-occurrence negative control. The test log (command, exit code, log sha256, revision) is the evidence under `.autonomy/evidence/MG-680/`.
- **FR-009**: The detector MUST be part of the Qt-free core, offline, with no provider contact, no file or network access of its own; reports and evidence hold musical data, track names and repository-relative paths only (no credentials, no absolute user paths).

### Key Entities

- **Motif**: the notes of a source passage (onset, duration, pitch), as in a planted label's `source.notes`.
- **Occurrence**: one place in the top voice where the motif recurs, with type, location and size (FR-002).
- **Development report** (`midigenesis.r6.development_report.v1`): the top-voice track, the motif summary, the options used and the ordered occurrences.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the top-voice plantings in the frozen planted set (24 songs x 6 top-voice transforms x 4 levels, minus refusals) are found at their labelled place with the mapped type; the test prints the found count per transform.
- **SC-002**: 0 occurrences start inside a labelled window after the planted notes are deleted (negative control, every top-voice planting).
- **SC-003**: Each of the 10 hand-built scenarios (1..9 and 4b) of User Story 1 gives the stated type, location and size.
- **SC-004**: Two runs on the same input give byte-identical reports.
- **SC-005**: Error rates (false positives, misses on natural songs) are not measured here; they are E04's output.

## Assumptions

- The motif is given by the caller (for the planted set: the label's source passage); finding motifs automatically is out of scope.
- Top voice only; inner voices and all-voice search come with R6-019.
- No CLI or MCP command is added in this feature (plan: core analysis only); a later feature may expose it.
- Offline only, zero outbound connections, 0 USD.
