# Feature Specification: "Each climax higher than the last" holds, or the words say where it does not

**Feature Branch**: `audit/tests-3`

**Created**: 2026-12-29

**Status**: Draft. Option A is chosen (ruling 532 of the lead, 2026-12-29).

**Input**: MG-5340: "Three climaxes over 7, 8 and 10 bars rise strictly." Acceptance: AC-1 three climaxes over 7, 8 and 10 bars rise
strictly, or the words of the specification are changed by a recorded decision; AC-2 every other length up to 64 bars still rises.

## Background

The engine `ne_multiple_climaxes` writes a passage with two or three climaxes. The seed decides how many. Its description promises
"each peak higher than the previous one (short spans of four to six bars may merge a dip)". MG-245 (User Story 2, scenario 4) promises
the same without an exception.

**The fault**: with three climaxes the promise does not hold at 7, 8 and 10 bars. The planned energy of each climax, worked out from
the formula:

| Bars | Climax 1 | Climax 2 | Climax 3 | |
|---|---|---|---|---|
| 7 | 0.66 | 0.90 | 0.86 | the last is lower than the second |
| 8 | 0.74 | 0.71 | 0.94 | the second is lower than the first |
| 10 | 0.75 | 0.75 | 0.95 | the first two are equal |

The cause: the top of a climax can fall between two bars, and then no bar reaches it. At 4, 5 and 6 bars a climax or a dip is missing,
which the description says. At 9 and at 11 to 64 bars three climaxes rise. Two climaxes rise at every length from 5 to 64.

**Harm**: small. The passage is playable and has its climaxes. Eight bars is a usual length, and there the build-up sags in the middle.

## What a repair of the notes would change

Eight bars is also the length of the catalogue's own test passage. A repair changes these kept values, all with three climaxes:

| Kept value | Place |
|---|---|
| engine, seed 2 (42 notes, `987d46db...`) | `tests/fixtures/portable_math/note_table_v1.tsv`, line 811 |
| engine, seed 2026 (42 notes, `9b70cacd...`) | the same, line 812; `tests/catalog/fixtures.json`, `ne_multiple_climaxes`; the generated `strategies.md` |
| loudness editor, seed 1 (128 notes, `03c14d16...`) | `note_table_v1.tsv`, line 134 |

Line 810 (seed 1, two climaxes) would stay. The table says of itself "never changed in place": a new table would be needed. The
engine would need version 2, which changes the catalogue's checksum in every new export. Songs made before with three climaxes at 7, 8
or 10 bars would be reported as `differs` when they are made again. No golden song is known to use this engine: the search in the
song and plan fixtures found none.

## The choice

- **Option A, chosen by ruling 532: change the words.** The description says where a step up can be missing. No note, kept value or song changes.
  It can be taken back at any time.
- **Option B: change the notes** at 7, 8 and 10 bars, by moving each climax to the middle of its bar. The climaxes are then 0.8, 0.9 and
  1.0. All values above change, and old songs get the false `differs`, unless the old notes stay available as version 1.

The requirements below are for option A. Moving the climaxes at 7, 8 and 10 bars belongs into the next collected permanent version of the
music (decision 456), where the changed goldens are named first.

## Clarifications

### Session 2026-12-29

- Q: Who chooses? → A: The lead. Option A is chosen by ruling 532 of 2026-12-29, the recorded decision that AC-1 asks for.
- Q: Does "rise" mean the plan or the sound? → A: The planned energy per bar. A top that lasts two equal bars counts as one climax.
- Q: What about a section with its own TENSION? → A: It shifts the whole plan and can cut the highest climaxes to the same limit. This is
  how MG-673 made it, and it stays outside this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The description is true (Priority: P1)

A person looks for an engine for an eight-bar build-up and reads what this one does.

**Why this priority**: it is the only thing option A changes.

**Independent Test**: read the engine's description and compare it with the planned energy at every length from 4 to 64 bars.

**Acceptance Scenarios**:

1. **Given** the description, **When** the person reads it, **Then** it names 4 to 8 and 10 bars as the lengths where, with three
   climaxes, a dip or a step up can be missing.
2. **Given** three climaxes over 9 or 11 to 64 bars, **When** the plan is made, **Then** there are three, each higher than the one before.
3. **Given** two climaxes over 5 to 64 bars, **When** the plan is made, **Then** the second is higher.

### Edge Cases

- Fewer than four bars: refused, as before.
- Four bars with two climaxes: they merge, as the description says.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The description of the engine MUST be: "Two or three energy peaks separated by dips, each peak higher than the previous
  one. With three peaks over 4 to 8 or 10 bars, or two over 4, a dip or a step up can be missing."
- **FR-002**: An amendment in the folder of MG-245 MUST correct scenario 4 of its User Story 2 in the same words and name the decision.
- **FR-003**: A check MUST go through every length from 4 to 64 bars with two and with three climaxes and find a missing step only at the
  lengths that the description names.
- **FR-004**: No note, kept value of the table above, version number or stored song may change.

### Key Entities

- **Climax**: a bar, or two equal bars side by side, whose planned energy is higher than that of the bars around it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At all 61 lengths from 4 to 64 bars, for two and for three climaxes, the description is true.
- **SC-002**: The four kept rows of the table of notes and the kept value of the catalogue are unchanged.

## Assumptions

- The numbers in Background are worked out from the formula of MG-245, outside the program. That line 134 has three climaxes was
  confirmed by working out its checksum from the formula; lines 811 and 812 by their number of notes (42; two climaxes give 40).
- Offline and local: no provider, no network, no spend, no privacy change.
- Evidence: the logs of the tests, from the gate that records the feature.
- Out of scope: the other four engines of MG-245.
