# Feature Specification: A note value in a request is not a metre (MG-3952)

**Feature Branch**: `feat/mg-3948-3953-prompt-words`

**Created**: 2026-12-22

**Status**: Draft

**Input**: "techno with 1/16 hats" is planned in the metre 1/16, because every fraction in a request counts as a metre. Source: research
ledger review of 2026-12-22 (RP-733), handoff row 4.

## Clarifications

### Session 2026-12-22

Nobody was asked; each answer is the recommended default and can be changed later.

- Q: Does every fraction before a note word count as a note value, also "a 6/8 arp"? → A: No. With an upper number above 1 only "note" or
  "notes" makes it a note value (FR-001), because "a 6/8 arp" usually names the metre. The ledger row had no such limit.
- Q: May a word stand between, as in "1/16 closed hats"? → A: Yes, one word of a published list (FR-002).
- Q: Which fractions can be a metre when the two readers accepted different ones? → A: 1 to 32 over 2, 4, 8 or 16, which both accepted
  (FR-003).
- Q: Where does the note about "0/4" appear? → A: With the other conflict lines of the command line; compose lists it among the words
  without effect.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Note values stay note values (Priority: P1)

A musician writes "techno with 1/16 hats". The song is in 4/4, not in 1/16.

**Why this priority**: the wrong metre changes the whole song, and note values are common in such requests.

**Independent Test**: read a table of requests and compare the metre.

**Acceptance Scenarios**:

1. **Given** "techno with 1/16 hats", **When** planned, **Then** the metre is 4/4 and its source is not "explicit".
2. **Given** "in 6/8", **When** planned, **Then** the metre is 6/8, stated.
3. **Given** "7/8 with 1/8 notes in the bass", **When** planned, **Then** the metre is 7/8.
4. **Given** "1/8 notes over a 7/8 groove", **When** planned, **Then** the metre is 7/8. (Planted: every fraction counts; scenarios 1 and 4
   fail.)

### User Story 2 - An impossible metre is named (Priority: P1)

A request with "0/4" does not make a song with zero beats in a bar.

**Why this priority**: today such a request reaches the planner with zero beats.

**Independent Test**: read "a song in 0/4".

**Acceptance Scenarios**:

1. **Given** "a song in 0/4", **When** read, **Then** no metre is stated and exactly one note names "0/4". (Planted: zero accepted.)

### User Story 3 - Studio and command line agree (Priority: P1)

The studio shows the metre that the command line would use for the same words.

**Why this priority**: two readers with two rules give two songs for one request.

**Independent Test**: compare both for 20 made-up requests.

**Acceptance Scenarios**:

1. **Given** each of 20 made-up requests, **When** both readers read it, **Then** they give the same metre or both give none. (Planted: only
   one reader corrected.)

### User Story 4 - Stored work stays as it is (Priority: P1)

**Why this priority**: a stored song must be reproducible.

**Independent Test**: compose an unmarked brief that holds "1/16".

**Acceptance Scenarios**:

1. **Given** a brief stored before the change with "1/16 hats", **When** it is composed again, **Then** its request equals the earlier one and
   one note says that the fraction was read as the metre. (Planted: the new reading used for it.)

### Edge Cases

- "1/16-note hats", "1/8 bass line", "1/16 closed hi-hats": note values; one describing word may stand between.
- "a 6/8 arp" and "a 3/4 roll": metres, because only "note" makes a fraction with more than one part a note value ("3/16 notes").
- "1/16th notes", "50/50", "on 12/25/2026", "1/3 louder": no metre, as before.
- "33/4": no metre and one note, like "0/4".
- "waltz with 1/8 hats": 3/4 from the genre word.
- Two metres in one request: the first one wins, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In a new request, a fraction MUST count as a note value and not as a metre when a note word follows it directly or after one
  describing word, and either its upper number is 1 or the note word is "note" or "notes".
- **FR-002**: The note words are: note, hat, hihat, hi-hat, bass line, bassline, arp, arpeggio, roll and triplet, each also in the plural. The
  describing words are: straight, swung, dotted, closed, open, steady, running, fast, soft, synth and bass. Both lists MUST be published.
- **FR-003**: The first fraction that is no note value and has 1 to 32 beats of 2, 4, 8 or 16 MUST be the metre.
- **FR-004**: A fraction with an upper number outside 1 to 32 MUST give no metre and one note that names it: a conflict line where the command prints those, else the list of words without effect.
  The studio's Brief tab shows that line as a note under the text.
- **FR-005**: The studio's brief reader and the command line's reader MUST use one rule for new requests, the genre word
  "waltz" (3/4 when no fraction gives the metre) included; until now only the command line read it.
- **FR-006**: New and stored requests are told apart as in MG-3948 (FR-004 to FR-007 there); the mark has a new value for this rule, which
  includes whole words. A brief marked with the value of MG-3948 keeps the metre rule it was stored with.
- **FR-007**: A metre set in its own field or by an option wins over the text, as before. Nothing is sent and no provider is contacted.

### Key Entities

- **Note value**: a fraction that says how long a note is, for example 1/16.
- **Reading mark**: as in MG-3948.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All rows of the request table get the stated metre, and the planted earlier pattern fails at least two rows.
- **SC-002**: "0/4" and "33/4" give 0 metres and 1 note each.
- **SC-003**: 20 of 20 made-up requests get the same metre from both readers.
- **SC-004**: 0 of the recorded plan and MIDI hashes of the existing request checks change.

## Assumptions

- Predecessors: MG-3321, and MG-3948 for the mark; both are delivered on the same branch.
- The metre reader of the adherence check is versioned and is not changed here.
- A fraction with 1 or 32 below is no metre in the text of a new request; the metre field still takes it.
