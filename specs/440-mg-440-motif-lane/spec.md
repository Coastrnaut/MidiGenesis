# Feature Specification: MG-440 Motif lane

**Feature Branch**: `440-mg-440-motif-lane`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-440 Motif lane: Show motif occurrences and related transformations. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Derived from stored motifs/lineage; unknowns labeled. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-439. The motif lane is a read-only view. It is derived only from what the song stores: the motif definitions (their notes as scale steps and durations, and their recorded provenance) and the motif tag on each note. It never guesses motifs from notes that carry no motif tag, and it never changes the song.

## Clarifications

### Session 2026-11-30

These were resolved autonomously as documented, reversible defaults (worktree agent rules). None of them is an owner approval, and no owner blocker was found.

- Q: What counts as "lineage" for a song motif? → A: The provenance the song stores with each motif definition (generator and seed, or the source that created it). If the provenance is empty, the lane says "lineage not stored in the song". MGL theme lineage that is not stored in the song is out of scope here.
- Q: When several relations fit the same occurrence (symmetric motifs), which one is shown? → A: The first match in this fixed order: original or transposition, then inversion, then retrograde, then retrograde inversion. The label notes "also matches: …" for the others, so nothing is hidden.
- Q: Do notes need to touch end to start to form one occurrence? → A: Yes. A note continues the occurrence when it starts exactly where the previous tagged note on the same track ends. A note that starts together with the previous one stays in the occurrence and marks it "simultaneous notes" (unknown relation). Any gap or partial overlap ends the occurrence.
- Q: Is the lane saved? → A: No. It is rebuilt from the song whenever the song changes. It has no state other than the panel's filter.
- Q: What rhythm relations are supported? → A: The same durations, all durations multiplied by one integer factor of 2 or more (augmented), or all divided by one (diminished). In retrograde forms the duration order is reversed. Anything else is "rhythm does not match".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See where each motif occurs (Priority: P1)

The musician opens the motif lane and sees each stored motif with its origin, as recorded in the song (for example "song-engine theme seed=7"). Below it is every place the motif occurs: the track, the bar and beat where it starts and ends, and the number of notes. Selecting an occurrence gives its exact time range, so other views can show it.

**Why this priority**: Showing occurrences is the core of the feature.

**Independent Test**: On a fixture where a motif is placed three times on two tracks, the lane lists exactly three occurrences with the right tracks, start and end positions, and note counts, all matching the tagged notes.

---

### User Story 2 - Understand how each occurrence relates to the motif (Priority: P1)

For each occurrence the lane states its relation to the stored motif in words: "original", "transposed up 2 scale steps", "inverted", "retrograde", "retrograde inversion", "augmented ×2", "diminished ÷2", combinations of these, or "fragment (first 3 of 5 notes)". When the relation cannot be established from the stored data, the lane says so and why. Possible reasons are "unknown relation: pitches do not match a supported transformation", "unknown: notes outside the key's scale", or "unknown motif: not stored in the song". It never presents a guess as fact.

**Why this priority**: The acceptance gate requires the lane to derive from stored motifs and to label unknowns.

**Independent Test**: For each supported transformation, an occurrence built by applying it to the stored motif is labeled with exactly that transformation. Occurrences that are altered by hand, use an undefined motif, or contain notes outside the scale are labeled unknown with the matching reason.

---

### User Story 3 - Read the lane without seeing it (Priority: P2)

A screen-reader user gets the same information as a text list, one line per motif and one per occurrence. The lane can be filtered to a single motif.

### Edge Cases

- A song without motifs or without tagged notes: the lane says "No stored motifs" or "No motif occurrences".
- A motif tag that names no stored motif: the occurrences are listed under "Unknown motif '<id>'" with the relation "unknown motif: not stored in the song".
- Tagged notes with gaps or rests between them start a new occurrence. A run longer than the motif is split into motif-length occurrences, as produced by repetition.
- An occurrence shorter than the motif is checked as a fragment (a prefix of the motif). If it does not match, the relation is labeled unknown.
- Chords inside an occurrence (simultaneous tagged notes): the relation is labeled "unknown: simultaneous notes".
- The key used to read scale steps is the key in force at the occurrence's start (song key or key change).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The lane MUST list every stored motif with its identifier, length in notes, total duration and recorded provenance, in the order the song stores them.
- **FR-002**: The lane MUST list every occurrence, meaning a maximal run of contiguous tagged notes on one track, split at the motif length. Each entry gives the track, the start and end position as bar and beat, the exact time range, and the note count. Occurrences are grouped under their motif.
- **FR-003**: For each occurrence, the relation to the stored motif MUST be derived only from the stored definition and the occurrence's notes, read as scale steps in the key in force. Supported relations are identity, transposition by scale steps, inversion, retrograde, retrograde inversion, augmentation or diminution by an integer factor, combinations of a pitch relation with a rhythm relation, and prefix fragments.
- **FR-004**: When no supported relation matches, or the data needed is missing, the relation MUST be labeled unknown with one of these reasons: "pitches do not match", "rhythm does not match", "notes outside the key's scale", "simultaneous notes", or "motif not stored".
- **FR-005**: Building the lane MUST NOT change the song and MUST be deterministic.
- **FR-006**: The lane MUST NOT require a GUI, the network or an audio device.
- **FR-007**: A keyboard-operable studio panel MUST show the lane as a readable list. It needs a motif filter and an accessible name for every control, and it must report the time range of the selected occurrence to other views. The panel is not docked in this feature.

- **FR-008**: The motif lane MUST involve no provider, network, transcript or personal data.

### Key Entities

- **Motif entry**: identifier, notes (scale steps and durations), provenance, occurrences.
- **Occurrence**: motif identifier, track, notes, time range, bar and beat positions, relation.
- **Relation**: a known label (pitch part plus rhythm part, or fragment), or unknown with a reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the fixtures, 100% of tagged notes belong to exactly one listed occurrence, and no untagged note appears in any occurrence.
- **SC-002**: 100% of occurrences generated by a supported transformation are labeled with exactly that transformation.
- **SC-003**: 100% of altered, untagged-definition, out-of-scale and simultaneous-note occurrences are labeled unknown with the correct reason. None of them is labeled as a known relation.
- **SC-004**: Building the lane leaves the song byte-identical.
- **SC-005**: 100% of panel controls have accessible names and are reachable by keyboard.

## Assumptions

- Motifs are compared in scale steps, as the stored definitions are, so diatonic transposition counts as transposition even when the semitone intervals differ.
- Velocity and articulation are not part of a motif's identity.
- Non-goals: discovering untagged motif-like patterns, MGL lineage beyond the stored provenance text, editing motifs from the lane, drawing inside the timeline view (the lead integrates), docking.
