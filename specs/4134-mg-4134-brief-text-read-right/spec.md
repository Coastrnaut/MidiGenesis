# Feature Specification: A brief's tempo in words, its refusals, its corrections and its note values are read right (MG-4134)

**Feature Branch**: `fix/brief-faults`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Seen on 37b6567bed: "one forty BPM" is read as 40; "without drums" gives drums; the first tempo beats a correction
("120 bpm, no, 126"); "1/16 hats" becomes the metre 1/16. Source: research page rp409-rp760-briefs-and-workflows.md (research/paper),
ledger row MG-4134 (AC-1..AC-5).

## Clarifications

### Session 2026-12-22

Nobody was asked (autonomous run); each answer is the recommended default and can be changed later.

- Q: Should a refused part be removed from the plan, or only kept out of the stated parts and reported? → A: Kept out of the stated parts
  and reported (FR-002); the preset's always-kept parts are not removed, which AC-2 allows.
- Q: Where does the person see the refusal and correction lines? → A: Where the request's conflicts already appear: the conflict lines of
  `midigenesis generate` and a new `notes` list of the read-back (`--read-back`; text lines "read-back note: ...", JSON key `notes` only when
  there is one, so earlier read-backs keep their bytes). A brief read with the newest reading shows the same lines too (added on
  2026-12-22 after a reader's finding that a studio brief and compose said nothing): as warnings of `studio song create --brief` and as
  `request_notes` (JSON) and "note: ..." lines (text) of `midigenesis_ws compose --brief`; a correction line only when the brief has no
  tempo field, since the field wins.
- Q: Does a correction word also correct a key or a metre? → A: No, only a tempo; keys and metres keep their first-wins rule.
- Q: Is "tempo one forty" (number words after the word "tempo") read? → A: No; spoken forms count only before a tempo unit, as the earlier
  number words do (FR-001).
- Q: Can "no" be a correction, a refusal of a tempo and a refusal of a part? → A: Yes, and the words around it decide (rule of
  2026-12-22, after two readers' findings: the first wording let "no 808 drums" correct the tempo to 808, the second let "no 140 bpm
  stuff" become the tempo). "no" before an instrument word refuses the part. "no" (or "not") just before a tempo refuses that
  tempo, unless stronger words of correction (make that, wait, rather, I mean) or the end of the sentence show that it replaces the
  first ("120 bpm, no, 126"; "120 bpm. No, 126."). A number that counts something ("no 808 drums") is neither. If it is unclear,
  the first tempo stays and a line says so (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A tempo said the way musicians say it (Priority: P1)

A musician types "funk at one forty BPM". The song is at 140 BPM, not 40.

**Why this priority**: a tempo a hundred beats too slow ruins the song, and "one forty" is the common spoken form.

**Independent Test**: read a table of tempo phrases and compare the tempo.

**Acceptance Scenarios**:

1. **Given** "one forty BPM", "one eighty bpm" and "one seventy-four beats per minute", **When** read as a new request, **Then** the tempi are
   140, 180 and 174.
2. **Given** "forty BPM", **When** read, **Then** the tempo stays 40.
3. **Given** "one hundred forty bpm" and "ninety bpm", **When** read, **Then** 140 and 90, as before.
4. **Given** the same phrases in the studio's brief, **When** the brief is planned, **Then** the plan has the same tempo as the command line.
   (Planted: today's reading, which gives 40 for "one forty BPM"; scenario 1 fails.)

### User Story 2 - A refused part is not added (Priority: P1)

A musician types "lo-fi beat without drums". The text must not ask for drums, and when the part stays anyway the person is told plainly.

**Why this priority**: today the word "drums" asks for drums even when the person refuses them.

**Independent Test**: read requests with "without", "no" and "minus" before an instrument word and look at the stated parts and the notes.

**Acceptance Scenarios**:

1. **Given** "ambient without an arpeggio", **When** planned, **Then** no arpeggio part is added from the text.
2. **Given** "lo-fi beat without drums", **When** read, **Then** drums are not a stated part, and one line says that leaving a part out by the
   text is not understood and names "drums". (Planted: the refusal word ignored; the part is stated and no line appears.)
3. **Given** "drums and no bass", **When** read, **Then** drums are stated, bass is not, and the line names "bass".

### User Story 3 - A correction wins (Priority: P1)

A musician types "120 bpm, no, 126". The song is at 126 BPM.

**Why this priority**: people correct themselves while typing; the first value today beats the correction.

**Independent Test**: read requests with a correction word between two tempi.

**Acceptance Scenarios**:

1. **Given** "120 bpm, no, 126", **When** read, **Then** the tempo is 126 and one line names the correction ("tempo 120 corrected to 126").
2. **Given** "at 100 bpm, sorry, 104 bpm" and "90 bpm, I mean 96", **When** read, **Then** 104 and 96.
3. **Given** "100 bpm then 120 bpm", **When** read, **Then** 100 with the line about several tempi, as before (no correction word).
   (Planted: the first value wins; scenario 1 fails.)
4. **Given** "techno at 130 BPM, no 808 drums", "120 bpm, no 16 bar intro" or "house at 120 bpm, make that 32 bars", **When** read
   on the command line and by the studio's reader, **Then** both keep the first tempo (130, 120, 120) and no correction line is given.
   (Planted: any number after a correction word replaces the tempo; scenario 4 fails.)

### User Story 4 - Note values stay note values (Priority: P1)

"Funk at 100 BPM with 1/16 hats" stays in 4/4. This is delivered by MG-3952 in the same reading; this feature only checks it.

**Acceptance Scenarios**:

1. **Given** "Funk at 100 BPM with 1/16 hats", **When** planned, **Then** 4/4 at 100 BPM. (Planted: MG-3952's "every fraction counts";
   the row fails.)

### User Story 5 - Stored briefs replay unchanged (Priority: P1)

**Why this priority**: a stored song must be reproducible.

**Independent Test**: compose stored briefs without the mark that hold "one forty BPM", "without drums" or "120 bpm, no, 126".

**Acceptance Scenarios**:

1. **Given** a stored brief without the mark, **When** composed again, **Then** its request equals the earlier one and one note names each
   difference (for example "\"forty BPM\" is 40 BPM", the words the earlier reading took). (Planted: the new reading used for it.)
2. **Given** a brief marked 2 (MG-3948), **When** composed, **Then** it keeps the tempo and refusal rules it was stored with.

### User Story 6 - The adherence contract describes the key rule in use (Priority: P3)

The contract page of the adherence check names the present key rule.

**Acceptance Scenarios**:

1. **Given** the page docs/lab/engineering/rounds/round6/contracts/adherence.md, **When** read beside the code, **Then** its key-evidence rule
   names `tonic_and_mode` for major and minor plan keys and `tonic_and_pitch_class_set` (tonic equal and scale set equal) for other modes,
   and the statuses met, violated, ambiguous (a tie, or a third share under 0.05) and not_estimable. (Documentation only: no planted fault;
   the page is read beside the code at converge.)

### Edge Cases

- "one forty-five bpm" is 145; "one oh five bpm" is not read (no "oh" form) and stays as before.
- "two ten bpm" is 210 and is then held to the composer's limit with the existing limit line.
- "one forty" without a tempo unit is no tempo, as any number without a unit.
- "one hundred and forty bpm" is 140 (the existing form).
- "no drums" at the start, "drums: no" and "not too much bass": only "without", "no", "minus" and "except" directly before the instrument
  word (an article "a", "an", "the" or "any" may stand between) count as a refusal; "not too much bass" is no refusal.
- "without a doubt, heavy drums": no instrument word follows "without" directly, so drums are stated.
- A correction word with no tempo after it ("120 bpm, no drums") changes nothing about the tempo.
- A number after a correction word that counts something ("no 808 drums", "no 16th note hats", "no 808s", "make that 32 bars"):
  the first tempo stays, with no line. One that is not taken for another reason ("I mean 350", "rather 70 (half time)", "no 140 bpm
  stuff"): the first tempo stays, and a line names the phrase.
- "not 140 bpm, 90 bpm", "no 100 bpm please, 128 bpm": the refused tempo never counts; the other one is the tempo, with a line
  naming the refused one.
- "120 bpm, no, make that 126", "120 bpm, no wait, 126", "120 bpm. No, 126.": 126, with the correction line.
- "a hundred and twenty bpm": 120.
- Two corrections ("120 bpm, no, 126, no, 128"): the last one wins.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In a new request, a ones word (one to nine) followed by a space or a hyphen and a number from ten to ninety-nine in words,
  directly before a tempo unit (one the tempo reader already reads: BPM, bpm, beats per minute, beats a minute), MUST give the hundreds-and-rest tempo ("one forty BPM" = 140). Every earlier number-word form keeps its value.
- **FR-002**: In a new request, an instrument word directly after "without", "no", "minus" or "except" (one of "a", "an", "the", "any"
  allowed between) MUST NOT be a stated part unless the same instrument is also asked for elsewhere in the text without a refusal, and the reading MUST add one line per refused instrument: "\"without drums\" is not understood: the text cannot leave a
  part out, so drums may still play". The line appears among `generate`'s conflict lines and in the read-back's `notes`.
- **FR-003**: In a new request, after a stated tempo, words of correction ("no" and the stronger "make that", "make it", "or
  rather", "rather", "I mean", "actually", "sorry", "wait", in any sequence such as "no, make that" or "no wait"), with commas,
  dashes, spaces or a sentence end around them ("120 bpm. No, 126."), and then a number of two or three digits from 20 to 300 MUST
  give the corrected value when nothing but punctuation or the end of the text follows the number (with or without a tempo unit),
  when "instead" follows it, or, after a stronger word, when a tempo unit or a closing word (please, then, ok, thanks, now)
  follows it ("actually 85 bpm with vinyl crackle", "make that 126 please"). Brackets, dashes and a new line may stand around the
  words ("120 bpm (no, 126)"). "no" after a tempo, with more words after the new tempo, refuses the new one ("house at 124 BPM, no
  140 bpm stuff" stays 124); at the end of the sentence it corrects ("house at 124 bpm, no 140 bpm" is 140). A tempo with "not"
  just before it, or with "no" just before it and no tempo earlier, never counts as the tempo ("not 140 bpm, 90 bpm" is 90; "why
  not 120 bpm" is no refusal). A number that is a count of something ("no 808 drums", "no 16 bar intro", "make that 32 bars")
  changes nothing. Every other number after words of correction that is not taken ("I mean 350", "rather 70 (half time)", "no 140
  bpm stuff", "actually 126 is better") MUST leave the first tempo and add the line `"<phrase>" is not read as a new tempo, so the
  tempo stays <bpm>`; a refused tempo adds `"not 140 bpm" is refused, so it is not the tempo`; a correction adds `tempo 120
  corrected to 126`; other tempi after the first add `several tempi stated; using the first (120 BPM)` to the request notes ("120
  bpm, no, let's do 126 bpm"). In doubt the first tempo stays and a line says so; a wrong number without a word is never given.
  Only tempi are corrected. A corrected or refused value is not "several tempi". "a hundred and twenty bpm" and "hundred and
  twenty bpm" are 120.
- **FR-004**: The studio's brief reader MUST use the command line's tempo rule for new requests, corrections included, so both
  give the same tempo for every text (for "techno at 130 BPM, no 808 drums" both give 130).
- **FR-005**: These rules belong to the newest reading of MG-3948 and MG-3952 (the mark value 3); a stored brief without the mark, or with
  the mark 2, keeps the rules it was stored with. A new or changed text whose readings differ is marked; the note of an unmarked stored
  brief names each difference in the wording of contracts/reading3.md §5.
- **FR-006**: The adherence contract page MUST describe the key rule in use (User Story 6).
- **FR-007**: Nothing is sent and no provider is contacted; the tempo field and the tempo option still win over the text.
- **FR-008**: A brief read with the newest reading MUST show its refusal and correction lines (the read-back's lines, one rule) on
  `studio song create --brief` (warnings) and `midigenesis_ws compose --brief` (`request_notes`, "note: ..." lines); with a tempo field
  the correction line is left out. A brief read with an earlier reading shows none (its reading note speaks).

### Key Entities

- **Reading mark**: as in MG-3948; value 3 now also covers tempo words, corrections and refusals.
- **Refusal**: "without", "no", "minus" or "except" directly before an instrument word.
- **Correction**: a correction word between a stated tempo and a following number.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All rows of the tempo table give the stated tempo; the planted earlier reading fails at least the three spoken forms.
- **SC-002**: 0 of the refusal rows state the refused part, and each gives exactly one line naming it.
- **SC-003**: All correction rows give the corrected tempo; the planted "first wins" fails at least two rows.
- **SC-004**: Command line and studio give the same tempo for 20 of 20 made-up requests.
- **SC-005**: 0 of the recorded plan and MIDI hashes of the existing request checks change; stored briefs replay byte for byte.
- **SC-006**: Each of AC-1..AC-3 has a check on the person's way (`midigenesis generate` with its read-back), each with its planted fault.
- **SC-007**: A brief with "without drums" and "90 bpm, no, 96" names both lines on `studio song create --brief` and on `midigenesis_ws
  compose --brief`; the planted "a brief says nothing" fails both.

## Assumptions

- Known limit, for a later entry (the lead, 23 December): a correction in spoken numbers ("one twenty bpm, no, one twenty-six")
  is dropped without the line FR-003 promises.

- Predecessors MG-3948 and MG-3952 are delivered on the same branch; their mark is reused, not a second one.
- A refused part is reported rather than removed: the offline planner keeps the drums, bass, lead and pad of a preset, and removing parts
  is a change of the plan contract outside this fault (AC-2 allows the plain report).
- The adherence check's own brief reader is versioned separately and is not changed here.
