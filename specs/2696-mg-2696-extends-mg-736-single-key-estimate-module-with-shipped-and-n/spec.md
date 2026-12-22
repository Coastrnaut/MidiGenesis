# Feature Specification: Key evidence for a phrase, honest ties and the full mode contract

**Feature Branch**: `feat/g-critique-4`

**Created**: 2026-12-21

**Status**: Ready for planning

**Input**: MG-2696, the rest of MG-736 (single key-estimate module) after its full review.

## Context

MG-736 estimates one key for a whole song. A person or a model who asks about eight bars gets no answer, a tie is shown as if one key had won,
and a phrase without a third is called major or minor although nothing in it decides that. This feature adds the reading for chosen bars and
for each section, shows ties and undecided modes as what they are, and pins the behaviour of every option combination in one test.
The existing estimate does not change.

## Clarifications

### Session 2026-12-21

Answered with documented defaults (all reversible lead decisions; no person was asked).

- Q: When is a mode unresolved? → A: When tied best keys include a major and a minor one, or when no third sounds above
  the estimated tonic, or when the third of the estimated mode does not outweigh the other third.
- Q: Which reading is used for bars and sections? → A: Notes only, so that a chord map never decides it; profile and bass weight as chosen.
- Q: Which error is stated? → A: The accuracy on real songs is not measured (the experiment E52, MG-809, is pending), so the text says so and shows the
  distance to the next key. No percentage is made up.
- Q: Is the Albrecht-Shanahan profile added? → A: No. Its source values cannot be verified (MG-876, deferred by the owner), so it stays refused.
- Q: Which chords belong to a section? → A: Those that start in it, named in the section's own key when that key is resolved.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask for the key of a phrase (Priority: P1)

A composer or a model asks which key bars 5 to 8 are in and sees the evidence.

**Why this priority**: most questions about a key are about a phrase, not about the song.

**Independent Test**: a planted song with bars 1-4 in C major and 5-8 in E flat major.

**Acceptance Scenarios**:

1. **Given** that song, **When** the key of bars 5-8 is asked, **Then** the answer is E flat major, with the best five keys and their scores, and the amounts of the
   major and the minor third.
2. **Given** a phrase of roots and fifths only, **When** its key is asked, **Then** the mode is unresolved with the reason that no third sounds.
3. **Given** a bar range that is empty, reversed or outside the song, **When** it is asked, **Then** the request is refused and says which bars exist.

### User Story 2 - Read ties and estimates as what they are (Priority: P1)

A person who looks at the song card sees "C major or A minor (tie)" when two keys fit equally well.

**Why this priority**: showing one of two equal keys is a false statement.

**Independent Test**: planted notes that fit two keys equally.

**Acceptance Scenarios**:

1. **Given** tied keys, **When** the song card or the phrase answer is shown, **Then** it names all tied keys joined by "or" with "(tie)".
2. **Given** a tie that contains the declared key, **When** the card is shown, **Then** it reports no mismatch.
3. **Given** a clear estimate, **When** the phrase answer is shown, **Then** its text says it is an estimate, names the closest other key and its distance, and says that the
   accuracy is not measured; the declared key stands in a separate field.

### User Story 3 - Follow the key through the sections (Priority: P2)

An arranger sees each section's own key and its chords in that key.

**Why this priority**: a song that modulates has no single key.

**Independent Test**: the same planted song with a section on each half.

**Acceptance Scenarios**:

1. **Given** two sections in different keys, **When** the sections are asked for, **Then** each row has its own key, and its chords carry names in that key.
2. **Given** a section whose key is tied, unresolved in its mode or undefined, **When** the rows are shown, **Then** its chords have symbols and no names in a key.

### User Story 4 - Trust that no option changed (Priority: P2)

A maintainer changes the key module and one test tells which mode, profile or input differs.

**Why this priority**: several product parts depend on the existing estimate.

**Independent Test**: planted changes of a profile value and of the chord-map rule.

**Acceptance Scenarios**:

1. **Given** the committed record, **When** the test runs, **Then** each combination of mode, profile and input gives the recorded keys and scores on each planted song.
2. **Given** a song, **When** it is transposed, moved by octaves, stretched in time, reordered, or given another chord map, declared key or drum part, **Then** the estimate moves or stays as
   the contract says; only the shipped mode may react to the last chord.

### Edge Cases

- No pitched note in the bars: the key is undefined with the reason; no mode is given.
- All twelve notes equally strong: undefined, flat distribution.
- A bar range together with the list of sections, or with a batch: refused.
- A song without sections: the section list is empty.
- The profile `as`: refused as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The key command MUST accept a bar range and answer for the notes that start in it; without the new options its output MUST stay byte-identical.
- **FR-002**: The phrase answer MUST contain the estimate, the best five keys with scores, the weights of the major and the minor third, and the mode as major, minor, unresolved (with its
  reason) or undefined.
- **FR-003**: Every text for a tie MUST name all tied keys; the song card MUST do the same and MUST NOT report a mismatch when a tied key equals the declared one.
- **FR-004**: An estimate MUST be labelled as an estimate with its closest rival, its distance and the statement that its accuracy is not measured; the declared key MUST be a separate field.
- **FR-005**: The key command MUST list each section's own key and the chords that start in it, named in that key only when the key is resolved.
- **FR-006**: A wrong bar range and a wrong combination of options MUST be refused with exit 2 and a text that names the valid bars.
- **FR-007**: One test MUST compare all eight combinations of mode, profile and input with a committed record on planted songs.
- **FR-008**: One test MUST check the invariance contract: transposition, octaves, time scale, note order, declared key, drums and chord map, for each combination.
- **FR-009**: The shipped estimate MUST stay bit-identical to its existing record, and the profile `as` MUST stay refused.

### Key Entities

- **Phrase key**: bars, estimate, best keys, thirds, mode, declared key, text.
- **Section key**: section name, phrase key, chords with symbol and name.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both halves of the planted song are read in their own key, 2 of 2.
- **SC-002**: 100 % of planted ties name every tied key, on the card and in the answer.
- **SC-003**: The existing record of 806 songs in 2 modes stays bit-identical.
- **SC-004**: Four planted faults (a changed profile value, a chord map read by the notes-only mode, only one key named for a tie, a phrase that reads the whole song) are each caught.

## Assumptions

- The tie rule of the frozen definitions (1e-9) is used unchanged; close but unequal keys are not called a tie, their distance is shown.
- The report on the two bass weights belongs to E52 (MG-809) and is neither done nor claimed here.
- Section-wise cadence reading exists already (MG-2035) and is not changed.
- Everything runs offline and only reads the song; no model or provider is contacted.
