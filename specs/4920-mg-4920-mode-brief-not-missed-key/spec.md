# Feature Specification: A brief in another mode is never called a missed key

**Feature Branch**: `feat/small-s1-music-language`

**Created**: 2027-01-01

**Status**: Draft

**Input**: MG-4920. "The key check compares a brief in another mode, e.g. D dorian, with an answer that is only major or minor and calls it a missed key. Own version; recorded values stay."

## The problem

The key check estimates a song's key from its notes. The estimate knows only major and minor keys. A song that was asked for in D dorian and
is in D dorian is estimated as D minor or C major, and the check says that the key was missed. It can never say anything else.

## Clarifications

### Session 2027-01-01 (defaults, reversible)

- Q: "Can't be judged", or judge the mode? → A: Can't be judged. The estimate has no profile for other modes.
- Q: Does an item that isn't judged count in the score? → A: No, neither for nor against.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No false miss (Priority: P1)

A person who asked for a song in D dorian reads that the mode can't be judged, not that the song missed its key.

**Why this priority**: it is the whole feature.

**Independent Test**: check a D dorian song against the description "a song in D dorian" in each place that shows the key check.

**Acceptance Scenarios**:

1. **Given** a brief in D dorian, **When** any song with notes is checked, **Then** the key check says that it can't be judged for this mode, with the estimated key beside it, and it counts neither as met nor as missed.
2. **Given** a brief in D minor, **When** a song is checked, **Then** every word and value is as before.
3. **Given** the earlier rule is asked for by name, **When** the same dorian song is checked, **Then** it gives the earlier value.
4. **Given** a brief whose only ask is D dorian, **When** the card of the studio shows the result, **Then** nothing is listed as not met, and the key is listed as not judged.

### Edge Cases

- `ionian` and `aeolian` are major and minor by other names and are judged as before, like every scale with the notes of major or minor on the same root.
- A song without a pitched note is still "cannot be estimated".
- A section of the brief with its own mode: its estimate row isn't judged either; the comparison with the declared key stays.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the asked key is in a mode that the estimate can't name, the key check MUST say so and MUST NOT report the key as missed, violated or not satisfied in the brief check, the plan check, the findings, the autonomous loop or the studio card.
- **FR-002**: Such an item MUST stay visible, marked as not judged, and MUST NOT count in the score, as a hard miss, or as met.
- **FR-003**: The new rule MUST carry its own name in the result; the earlier rule MUST stay callable and give its earlier values.
- **FR-004**: Results for major and minor keys MUST stay as they are, and no recorded result may be rewritten.

### New sentences

- "not run: the key can't be judged for this mode; the estimate from the notes names only major and minor keys, here C major"
- "the estimate from the notes names only major and minor keys, so this mode was not measured"
- Studio card: "Not judged: key, asked D dorian (…)"

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For five church modes that are neither major nor minor, on 12 roots, no check says missed.
- **SC-002**: The existing key checks for major and minor pass unchanged.

## Assumptions

- "Can't be judged" is chosen over judging the mode: a new mode measurement would need its own evidence.
- A brief with nothing else to judge has the full score of an empty check, as today; the list of asks says "unmeasured" beside it.
- No risk area, so no planted fault (decision 494); the earlier rule in the test shows the difference.
