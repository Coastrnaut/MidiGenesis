# Feature Specification: Seeded-fault song set and answer key

**Feature Branch**: `feat/mg-669-originality-screen` (group branch; lead rule 2026-12-05: about 5 related features per slot branch)

**Created**: 2026-12-05

**Status**: Draft

**Input**: MG-681 (R6-036), theme T4 (provider fault injection, re-check gate and revision strategies); Spec Kit prompts
docs/lab/round6/prompts.md#r6-036. Predecessor MG-675 (R6-018 planting library, pass). Consumers: the R6-094 fault
locator and the critique counterfactual harness. Paper reasons C05-R1, C06-R1.

## Clarifications

### Session 2026-12-05

- Q: How are the fault classes fixed? → A: Frozen in tests/r6/faults/README.md before any consumer runs; classes are
  additions to R6-018's library, never a second planting generator (FR-001, FR-002).
- Q: Are the diagnosis arms part of this feature? → A: Removed (E20 cut): a mock cannot speak to diagnosis and no
  recorded responses exist (FR-009).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One labelled fault set to score locators on (Priority: P1)

The engineering lead, a feature agent or the research lead scores a fault locator or a critique check. They need one
frozen set of songs, each carrying exactly one planted musical fault, and an answer key that says, for every song,
which fault class was planted, on which track, in which section and over which bars, so a locator's output can be
scored against it without a person.

**Why this priority**: without a shared labelled set, every locator is scored on different, unlabelled material.

**Independent Test**: regenerate the set from the frozen songs and seeds; every fault song is a valid song, every
answer-key entry agrees with the planted edit, and every hash in the manifest matches.

**Acceptance Scenarios**:

1. **Given** the 24 frozen R6-004 songs and the frozen fault classes, **When** the set is regenerated, **Then** each
   (song, class) pair gives either a fault song with one answer-key entry (class, track, section, bar range and the
   exact edit) or a recorded refusal with its reason, and the regenerated set is byte-identical to the committed one.
2. **Given** a fault song and its answer-key entry, **When** the edit recorded in the entry is applied to the original
   song, **Then** the result equals the fault song exactly (no unlabelled change, no missing labelled change).
3. **Given** the manifest, **When** its hashes are recomputed from the regenerated songs and the committed files,
   **Then** all match.
4. **Given** each fault class, **When** its entries are checked, **Then** the fault really is of that class (for example a
   wrong chord tone is outside the chord sounding at its onset, and a recurrence fault raises exact recurrence above
   the original song's value).

### User Story 2 - Detectable tampering (Priority: P1)

A consumer must be able to trust the set. If a fault song or a label is changed by hand, the check fails.

**Independent Test**: corrupt a copy of a label (a bar range, a pitch, a class) and of a song hash; the check reports
each corruption.

**Acceptance Scenarios**:

1. **Given** an answer-key entry whose bar range, track, pitch or class was edited, **When** it is verified against its
   song, **Then** at least one problem is reported.
2. **Given** a manifest hash that no longer matches, **When** the check runs, **Then** it fails naming the file.

### Edge Cases

- A song offers no place for a class (for example no chord-tone note, no bass to collide with, no section of at least
  two bars, no 4-note bar on the melody track): the pair is recorded as a refusal with a `fault.*` code; it is never
  silently skipped or replaced by another class.
- Locked tracks, notes and sections are never edited; when only locked material qualifies, the pair is refused.
- Drum tracks are never the faulted track.
- Songs that fail to compile are a hard failure of the check, not a refusal.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The fault classes MUST be frozen in tests/r6/faults/README.md before any consumer runs: `wrong_chord_tone`,
  `register_collision`, `broken_section_count`, `tempo_drift`, `recurrence_over_ceiling`, each with its definition.
- **FR-002**: Faults MUST be planted by the R6-018 planting library (as additions to it, never a second planting
  generator), deterministically from (song, class, seed), with the library's conventions (1-based bars, ticks at the
  song's PPQ, canonical hashes, no motif ids on planted notes).
- **FR-003**: Each answer-key entry MUST give: song, class, seed, track (name and id), section, first and last bar,
  start and end tick, the input and output song hashes, and the exact edit (removed, moved and added notes, tempo
  changes, section changes).
- **FR-004**: The set MUST cover the 24 frozen R6-004 songs x 5 classes with frozen seeds recorded in the answer key.
- **FR-005**: A verifier MUST rebuild the expected fault song from the original song and the entry's edit and report
  every disagreement with the actual fault song, and MUST check the class relation (FR-006).
- **FR-006**: Class relations: `wrong_chord_tone` moves chord tones of the sounding chord to non-chord tones by one
  semitone; `register_collision` moves a non-bass pitched track's notes in a 2-bar window down by whole octaves (at
  least one) to at or below the highest bass note sounding in that window; `broken_section_count` shortens one section
  of at least 2 bars by one bar and removes the notes that start in that bar (nothing shifted);
  `tempo_drift` replaces the tempo over one section of at least 2 bars by a steady 12 % drift (one tempo per bar) and
  restores the input tempo at the section end; `recurrence_over_ceiling`
  copies one bar (at least 4 onsets) of the top voice exactly over the following 3 bars, and the key records the exact recurrence (MG-671
  measure) before and after with the ceiling set to the before value (after > ceiling); eligible bars are tried in
  seeded order and the first copy that raises exact recurrence is planted, else the pair is refused.
- **FR-007**: tests/r6/faults/manifest.json MUST list the sha256 of answer-key.json and README.md and, per fault song,
  the canonical song hash and the sha256 of its Standard MIDI File bytes; the check recomputes them all.
- **FR-008**: CTest `governance.r6_fault_set_manifest` MUST regenerate the set, require byte-identical answer key and
  manifest, verify every entry, validate every fault song (it writes and reads back as a Standard MIDI File) and run the
  tampering cases.
- **FR-009**: The former diagnosis arms (no tools, precomputed facts, tool calls on the mock) are removed (E20 cut) and
  are not part of the set.
- **FR-010**: Offline only, zero outbound connections, 0 USD; the planting code stays Qt-free and deterministic.

### Key Entities

- **Fault label** (`midigenesis.r6.fault_labels.v1`): one planted fault with its answer-key fields and edit.
- **Answer key** (`midigenesis.r6.fault_set.v1`, tests/r6/faults/answer-key.json): all entries and refusals in song
  then class order.
- **Manifest** (`midigenesis.r6.fault_manifest.v1`, tests/r6/faults/manifest.json): hashes of the key, README and
  every fault song.

## Success Criteria *(mandatory)*

- **SC-001**: 120 (song, class) pairs are recorded (fault or refusal); at least 4 of 5 classes have at least 20 faults.
- **SC-002**: 100% of faults verify with 0 problems; 100% of fault songs round-trip as Standard MIDI Files.
- **SC-003**: 100% of manifest hashes match; every tampering case (at least 4 kinds) is reported.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(governance\.r6_fault_set_manifest)"` lists 1 test and it passes.

## Assumptions

- The prompt's "python -I generator script" is replaced by the C++ library and a C++ test tool (owner rule 2026-12-04:
  tooling is C++ and CMake; Python only in scripts/experiments). This is a reversible lead decision; it also follows the
  clarification that classes are additions to the R6-018 library, which is C++.
- The fault songs themselves are not committed: as in R6-018, each is pinned by hash and regenerated byte for byte;
  `--midi-out` writes them for experiment runs.
