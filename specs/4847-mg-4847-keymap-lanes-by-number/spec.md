# Feature Specification: The kit's key map finds a lane by name, code or number, never by words

**Feature Branch**: `feat/mg-4837-4839-true-texts`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4847 (found with MG-4576): "`studio sound check` and `factory post --keymap` find lanes by code, exact name or number, never by words, so GTR isn't missed."

## Background (facts at 5403759da5, by reading)

- A key map is a file that says, for each lane of one render kit, which keys sound. Two commands compare a song with it: the sound check, and the
  check after a factory reply. A silent note holds the factory's song.
- Today a track without an entry of exactly its name gets the first entry whose name is a *word* of the track name, lower case.
- So with a map that names lanes by their codes, the chord guitar "11 Chord chops guitar" (code GTR) gets no lane. "09 Synth bass" gets the entry BASS,
  which is another instrument, and "20 Tenor sax" gets SAX, the alto.
- The two chart dialects number their lanes differently: number 11 is the chord guitar in funk and the sequenced bass in industrial.
- The review scripts check the same rule a second time, on purpose. When the two differ, a verdict is "inconclusive".

**Words used.** *Lane number*: the number in front of a name, 11 in "11 Chord chops guitar". *Lane code*: the short name of a lane in a chart, such as GTR.

## Clarifications

### Session 2026-12-25

No person was asked: this was an unattended run. Each answer is the recommended default and can be changed.

- Q: What comes first when a map has the track's exact name and also an entry with its number? → A: The exact name.
- Q: Does a map of the other dialect make the sound check fail? → A: No. It makes it "pending", with a reason. A wrong file says nothing about the song.
- Q: Do the review scripts change too? → A: Yes. They compare themselves with the program on every call, and a difference makes a verdict "inconclusive".
- Q: How is a map's dialect told? → A: By its exact track names, as in MG-4576. A map with codes only isn't recognised.
- Q: What does `factory reprove` answer for a song whose first check compared words? → A: It can report another sound result although nobody changed the song. New records name the
  rule. For a record without that mark the report says beside the differences that the newer rule alone can be the reason. The old rule isn't kept.
- Q: Does a comparison by words stay as a last step, with a remark? → A: No. It names a wrong lane as easily as the right one.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each lane is compared with its own entry (Priority: P1)

**Why this priority**: a missed lane hides silent notes, and a wrong entry holds a good song.

**Independent Test**: a made-up map and a made-up song with the tracks "09 Synth bass", "11 Chord chops guitar" and "20 Tenor sax".

**Acceptance Scenarios**:

1. **Given** a map with GTR, BASS and SAX, **When** the song is checked, **Then** the guitar's silent note counts as silent, and the synth bass and the
   tenor sax are "unknown".
2. **Given** a map with "11 Made-up part", "09 Tenor sax" and "20 Chord chops guitar", **Then** each track is compared with the entry of its own number.
3. **Given** an entry with the track's exact name and another with its number, **Then** the exact name counts.
4. **Given** two entries with the number 11 and none with the exact name, **Then** the guitar is "unknown".

### User Story 2 - A map for the other dialect judges nothing (Priority: P1)

**Why this priority**: found by number, every lane would get another instrument's keys.

**Independent Test**: a funk song with a map of three industrial lanes that has no sounding key.

**Acceptance Scenarios**:

1. **Given** song and map, **When** the song is checked, **Then** no note is silent, all are "unknown", the result is "pending" and never "pass", and
   the reason names both dialects.
2. **Given** the same map after a factory reply, **Then** the song isn't held for silent notes, and the record gives the reason.

### User Story 3 - Both checkers still agree (Priority: P2)

**Independent Test**: the comparison of program and review scripts, with cases by code, by number, with a doubled number, and with the other dialect.

**Acceptance Scenarios**:

1. **Given** each case, **Then** all fields of both are equal.

### Edge Cases

- A map whose names are those of both dialects equally, or of neither (only codes or bare numbers): it's used.
- A song with none of the known track names: its dialect isn't known; exact name, code and number still count.
- "01" and "1" are the same number. "11th voice" has no number.
- A track whose only link to an entry is a word ("23 FX hits" and FX): "unknown", as for any lane that the map doesn't list.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Both commands MUST find a track's entry by the exact track name, else by the track's exact lane code, else by the lane number. They MUST NOT compare words.
- **FR-002**: If more than one entry has the track's number, the track MUST have no entry.
- **FR-003**: Names belong to the dialect of which more exact track names occur among them than of the other dialect; with equal counts, or none, no dialect is told. A map with one
  industrial track name and otherwise codes is therefore industrial. If the song's names and the map's names belong to different dialects, no entry may be used, the result MUST be
  "pending" when nothing else fails, and a reason MUST name both dialects.
- **FR-007**: The check against a parent song MUST find lanes by the same rule as the check without one.
- **FR-008**: A factory record that was checked with a key map MUST name the rule for lanes. When a record without that name is checked again and its sound result differs, the report
  MUST say that the newer rule alone can be the reason. The mark itself MUST NOT count as a difference.
- **FR-004**: A song whose tracks stand in the map by exact name MUST give the same result as before.
- **FR-005**: The review scripts MUST use the same rule in all three places where they look for a lane.
- **FR-006**: No file is written, no note is changed and nothing is sent by this feature.

### Key Entities

- **Key map**: entries with a name (track name, code or number), keys that sound, tested keys and a shift.
- **Reason**: one sentence in the answer, present only when the map isn't used.

## Acceptance points and planted faults

Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.

| Point | Test turns red when this fault is planted |
|---|---|
| FR-001 code | the step by lane code is left out (GTR is missed) |
| FR-001 words | the old word step is put back (synth bass gets BASS) |
| FR-001 number | the step by number is left out |
| FR-001 order, FR-004 | the number is tried before the exact name |
| FR-002 | the first of two entries with one number is taken |
| FR-003 | the comparison of dialects is left out |
| FR-005 | only the program or only the scripts get the new rule |
| FR-007 | the plants of FR-001, in the check against a parent |
| FR-008 | the mark is written for an older record too |

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a map that names lanes by code, the chord guitar's silent notes are found; today none is.
- **SC-002**: No track is compared with another instrument's entry in any test case.
- **SC-003**: The checks with the project's own industrial map give the same numbers as before.

## Visible wording for the owner (not approved)

`the key map is for the industrial lanes, and this song is funk: no key was checked against it`

`this song was checked before MG-4847, which finds a lane in the key map by its name, code or number and no longer by words; a different sound result can come from that alone`

## Assumptions

- The rule is the one in the specification of MG-4576 (FR-009 and FR-010 there), so that the warning before a render and these checks agree. MG-4576 leaves these
  two commands to this feature. It can use the lookup made here.
- Lane codes and track names are those of the chart language. No new list is made in the program; the scripts, which stay independent, hold a copy.
- The stamp of the review verdicts contains the hash of the script file, so new verdicts carry a new stamp. Stored verdicts aren't changed.
- A map given for a song that wasn't made from a chart is compared by number too, if its track names begin with numbers.
