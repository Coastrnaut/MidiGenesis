# Feature Specification: Engine limits in two contexts, and a filled section with a named substitution (MG-3789)

**Feature Branch**: `feat/g-engines-5`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3789: "Engine catalogue limits provenance and section substitution". Moved from MG-2605 AC-2 and AC-3; rests on MG-636 (measured limits, replacement engines).

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Which two situations does the ledger mean by "both contexts"? → A: The engine alone on the catalogue fixture, and the engine in a section inside a whole song.
- Q: Which input stands for "inside a song"? → A: One fixed, published input: C major, I V vi IV, 100 BPM, 4/4, section from bar 9, the fixture's register and seed.
- Q: Do the replacement hint and the planner prompt take the stricter of the two limits? → A: No. Both texts are fixed today; the second measurement is shown in the catalogue only.
- Q: May engines be changed so that their two limits agree? → A: No, that would change songs. A difference is shown, not repaired.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Limits that also hold inside a song (Priority: P1)

A musician looks up an engine before giving it a section. Today the catalogue tells the shortest section and the narrowest register
measured with the engine alone, from bar 1, in D minor. Research found engines that pass there and fail inside songs. The catalogue
now shows both measurements side by side and says how each was made.

**Why this priority**: a limit from one situation reads as a promise for all of them.

**Independent Test**: ask the catalogue for one engine and read two sets of limits, each with the input it was measured on.

**Acceptance Scenarios**:

1. **Given** any engine of the catalogue, **When** the person asks for it, **Then** the answer lists the limits measured on the engine alone and those measured on a section inside a song, each with key, tempo, meter, harmony, first bar, register and seed of its measurement and the engine's version.
2. **Given** the published table of all engines, **When** the person reads it, **Then** each engine has both measurements, and engines whose two limits differ are counted and marked.
3. **Given** an engine changes, **When** the published table is not renewed, **Then** the check of the table fails.

---

### User Story 2 - The section is filled and the change is named (Priority: P1)

A musician gives an engine a section that is too short for it, or a register that is too narrow. The song is still made: the section
holds notes of another engine of the same role, and one warning names the section, the track, the engine that was asked for and the one that played.

**Why this priority**: the general short-section check only shows that a song is made, not that the section sounds.

**Independent Test**: for each engine that research saw fail inside songs, make a song with one section below its limit and read the notes and the warning.

**Acceptance Scenarios**:

1. **Given** a song with one section shorter than an engine's limit, **When** it is compiled, **Then** the track has notes inside that section and one warning names section, track, requested engine and playing engine.
2. **Given** a song whose track register is narrower than an engine's limit, **When** it is compiled, **Then** the same holds for each section where the engine fails, and all notes lie in the register.
3. **Given** the other sections of the same track, **When** the requested engine can play them, **Then** it does, and no warning names them.

### Edge Cases

- An engine that fails in one of the two situations at every length: its limit there reads "none".
- An engine that fails above its measured limit in a certain song: the warning is given all the same; the limits are measurements, not promises.
- A role without a replacement engine that can play: the section is silent and announced, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The catalogue MUST publish, for every engine, the shortest section and the narrowest register measured in two situations: the engine alone (the catalogue's own fixture) and a section inside a song.
- **FR-002**: Each measurement MUST state its provenance: situation, key, tempo, meter, harmony, first bar, role, register, seed and engine version.
- **FR-003**: The answer for one engine and the published table MUST give the same values, and a check MUST fail when the table is out of date.
- **FR-004**: The limits of the first situation, and every line that the answer for one engine has today, MUST stay as they are.
- **FR-005**: When an engine cannot play a section and a replacement engine of the role can, the compiled song MUST have notes of the replacement engine inside that section and inside the track's register, and exactly one warning for it that names section, track, requested engine and playing engine.
- **FR-006**: Songs, plan prompts and warnings that exist today MUST NOT change.

### Key Entities

- **Measurement situation**: name and the musical input used.
- **Measured limits**: engine, situation, shortest section, narrowest register, reason below each.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the catalogue's engines have both measurements with provenance.
- **SC-002**: For 100% of the engines that research saw fail inside songs and that have a limit above one bar or one octave, the section below the limit has notes and exactly one warning that names the substitution.
- **SC-003**: The check fails when the second situation is replaced by a copy of the first (planted fault), and when a section is announced but empty (planted fault).
- **SC-004**: 0 changes in songs and prompts of before.

## Assumptions

- "Both contexts" in the ledger means the engine alone and the engine inside a whole song: the engine cookbook reports engines that pass the first and fail in the second.
- The section inside a song is in C major with the chords I, V, vi, IV, at 100 BPM in 4/4, and starts at bar 9 after eight bars of the same song. It keeps the register of the catalogue fixture so that the two measurements can be compared.
- The hint in the replacement warning and the prompt for planners keep the first measurement, because their texts are fixed.
- The engines research saw fail inside songs are those named in finding 3 of the engine cookbook: the form engines and five search or voicing engines.
