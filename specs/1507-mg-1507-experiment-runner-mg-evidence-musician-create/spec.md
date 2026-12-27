# Feature Specification: Song changes that follow metre and key changes

**Feature Branch**: `feat/b1000-evidence-1` (ledger id MG-1507)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1507 AC-1: mutation operators follow the bar's metrical accents and any later key
change. Fails when mutation treats 6/8 as 3/4 accents, or keeps the first key after a modulation."

## Background

The studio can vary a song with 66 named operators, such as "accent the beats" or "move the motif up a step". Two limits
are written in their reference page: beats are counted in quarter notes from the start of the song, so 6/8 is treated
like 3/4; and scale operators use the song's first key even after the song has changed key.

## Clarifications

### Session 2026-12-12

Autonomous defaults (reversible decisions, nobody was asked).

- Q: Which beat does 6/8 have? → A: The dotted quarter: beats on eighths 1 and 4. The same holds for 9/8 and 12/8. This
  is the rule the accompaniment and arpeggio generators already use.
- Q: And other metres? → A: The beat is the note value below the line: quarter in x/4, half in x/2, eighth in 5/8 and
  7/8. Groupings inside 5/8 and 7/8 are not recorded in a song, so none is invented.
- Q: What does "swing" do where the beat already has three parts? → A: Nothing. There are no off-beat eighths of the
  swung kind in 6/8, 9/8 or 12/8, nor in bars whose beat is an eighth (3/8, 5/8, 7/8), so those bars are left alone, and
  a region with only such bars is reported as not applicable.
- Q: Do songs that worked before change? → A: No. In x/4 songs with one key every operator gives the same notes as before.
- Q: Are moves by a sixteenth affected? → A: No. They are grid moves, not accents.
- Q: How are the changed operators marked? → A: Their version goes from 1 to 2. Operator names stay. The catalog version,
  which names the whole set, goes from `mg.mutations.v1` to `mg.mutations.v2` (changed in the second review).
- Q: Can the first set still be run? → A: No, it is gone, and the reference page says so. Work that was recorded with it is
  refused when somebody wants to continue or repeat it; songs that are finished stay valid.
- Q: Does "keep a refinement" ask every caller for the set? → A: Yes. A request without it could be an old one, and the two
  cannot be told apart. The tool description and the refusal both name the value to give.

### Session 2026-12-23

- Q: Which operators does User Story 3 scenario 1 promise unchanged notes for? → A: Each of the ten recorded operators (all changed kinds among them), as SC-003 and FR-013 measure (reader acac, 2026-12-23, metre-and-key.md CHK007, requirements.md #15).
- Q: Which bars does swing leave alone? → A: Bars whose beat has three parts (6/8, 9/8, 12/8) and bars whose beat is an eighth (3/8, 5/8, 7/8); FR-003 and the earlier answer now agree (reader acac, 2026-12-23, requirements.md #6).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Accents follow the bar (Priority: P1)

A musician varies a 6/8 tune. Accents fall on beats 1 and 4, and the notes between are the ones made quieter.

**Why this priority**: it is the first half of the acceptance text.

**Independent Test**: CTest `test_mutation_meter_key`, cases for metre.

**Acceptance Scenarios**:

1. **Given** a 6/8 bar with six eighths, **When** "accent beats" runs, **Then** eighths 1 and 4 are accented and no other.
2. **Given** the same bar, **When** "ghost off-beats" runs, **Then** eighths 2, 3, 5 and 6 become quieter and 1 and 4 stay.
3. **Given** the same bar, **When** "syncopate" runs, **Then** the note on eighth 1 or 4 moves one eighth earlier.
4. **Given** a song with a 7/8 bar followed by 4/4, **When** "accent beats" runs on the 4/4 bar, **Then** accents fall on
   that bar's own quarters.

---

### User Story 2 - Scale steps follow the current key (Priority: P1)

A musician varies the part of a song after a change from C major to A major. The new notes are in A major.

**Why this priority**: it is the second half of the acceptance text.

**Independent Test**: CTest `test_mutation_meter_key`, cases for key.

**Acceptance Scenarios**:

1. **Given** a song in C major that changes to A major at bar 5, **When** a scale operator runs on bars 5 to 8, **Then**
   every note it writes is in A major.
2. **Given** a region across the change, **When** the operator runs, **Then** each written note is in the key at its place.
3. **Given** the same song, **When** a chord operator changes a chord after the change, **Then** the new chord, its name
   and its Roman numeral are those of A major.
4. **Given** "tonic pedal" across the change, **When** it runs, **Then** each bar gets the tonic of its own key.

---

### User Story 3 - Old songs vary as before (Priority: P1)

**Why this priority**: recorded results and tests depend on it.

**Independent Test**: the existing CTest `test_mutation_catalog`, and CTest `test_mutation_recorded_songs`.

**Acceptance Scenarios**:

1. **Given** a 4/4 song with one key, **When** each of the ten recorded operators (all changed kinds among them) runs
   with a given seed, **Then** the notes are the same as before.
2. **Given** a staged campaign or a kept refinement from before this feature, **When** somebody continues or repeats it,
   **Then** it is refused with the reason and the advice to start again.

### Edge Cases

- A key change to a scale that has no seven steps: an operator that needs seven steps reports "not applicable" if any
  key in its region lacks them.
- A staged campaign that was started with the first set: it can be neither resumed nor run on. Exporting the songs it has
  finished still works.
- Two key changes at the same bar: the later entry counts, as elsewhere in the studio.
- A note copied into a bar with another key ("sequence"): the copy is fitted to the key of the bar it lands in.
- A chord moved or copied over a key change: its Roman numeral is written anew for the key at its place.
- 3/8 and 2/2: eighth and half note beats. 2/2 songs therefore vary differently from before; only x/4 is promised unchanged.
- Locked notes, chords and sections: unchanged, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: "Accent beats", "ghost off-beats" and "syncopate" MUST take the beat of the bar a note is in, counted from
  that bar's start: three units below the line in 6/8, 9/8 and 12/8, one unit otherwise.
- **FR-002**: "Syncopate" MUST move a note by one third of the beat where the beat has three parts, by half otherwise.
- **FR-003**: "Swing" MUST leave alone bars whose beat has three parts (6/8, 9/8, 12/8) and bars whose beat is an eighth
  (3/8, 5/8, 7/8), and report "not applicable" if nothing is left.
- **FR-004**: Every operator that uses the key scale MUST use the key in force at the place of the note or chord it writes.
- **FR-005**: Chord names and Roman numerals written by an operator MUST be those of the key at the chord's start.
- **FR-006**: In x/4 songs without key changes every operator MUST give the same result as before for the same seed.
- **FR-007**: The operators whose behaviour changed MUST carry version 2; all others stay at 1.
- **FR-008**: The reference page MUST describe the new rule, and the two old limits MUST be removed from it.
- **FR-010**: The catalog version MUST be recorded in the request that re-creates a kept refinement and in the checkpoint of
  a staged campaign.
- **FR-011**: A "keep a refinement" request and a staged campaign checkpoint with another catalog version, or with none,
  MUST be refused before anything runs. The message MUST say to start again and that songs made so far stay valid.
- **FR-012**: The reference page MUST say that the first set is gone and that 2/2 songs now vary differently.
- **FR-013**: FR-006 MUST be checked against hashes recorded with the code before this feature, for ten operators. A missing
  hash MUST fail the check, never skip it.
- **FR-009**: Locks, random order and error codes MUST stay as they are.

## Success Criteria *(mandatory)*

- **SC-001**: In 6/8, 100% of beat accents fall on eighths 1 and 4, and none elsewhere.
- **SC-002**: After a key change, 100% of notes written by scale operators are in the new key.
- **SC-003**: For a 4/4 song with one key, 10 of 10 sampled operators, all the changed kinds among them, give the recorded
  song of the code before this feature.

## Assumptions

- A song stores its metre and key per bar; nothing is guessed from the notes.
- The operators make no claim about musical quality.
- No provider is contacted.
