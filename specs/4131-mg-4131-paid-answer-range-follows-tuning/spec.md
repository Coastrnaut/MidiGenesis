# Feature Specification: A paid answer is judged by the song's own tuning, says why it was refused, and is kept

**Feature Branch**: `fix/mg-4131-tuned-range` (spec folder `specs/4131-mg-4131-paid-answer-range-follows-tuning`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4131 (found by the re-check of MG-2166, G1 and G3). In a song tuned to drop D, C sharp or C, an AI answer
for the guitar is refused after it was paid for, because the range check knows standard tuning only. The song itself has
such notes and every other song check allows them. The answer is not kept, and the person sees only a code. The same
check judges revisions and the parts of a full song. The synth bass of a song opened from a file is hit too, below E1.

## Clarifications

### Session 2026-12-22

- Q: When a low tuning is chosen, may the check become stricter for a sound that already goes lower (picked bass, B0)? → A: No. A paid answer that was accepted before is never refused because of this feature; inside either range is enough (FR-002).
- Q: Where does the person find a refused answer: in Approvals or elsewhere? → A: In AI activity, as "Refused AI answers". Approvals holds only what can be approved, and a refused answer must not look like it can (FR-008).
- Q: What of the answer is stored? → A: Its notes and the program's reasons, not the model's words. Conversation text has its own encrypted store, which the person switches on (FR-014).
- Q: Does an answer that was refused stop the remaining requests of the action? → A: No, as decided in MG-4048: it was received and judged. Only an answer that cannot be stored stops them (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The song's own low notes are welcome in an answer (Priority: P1)

A person has a song in drop C with a distorted guitar. They select two bars of the guitar, choose "Vary with AI" and
send one paid request. The answer uses the open low C (note 36). It waits in Approvals like any other answer.

**Why this priority**: today the whole answer is thrown away although nothing is wrong with it. Trying again costs again.

**Independent Test**: in the studio window (offscreen, a MOCK provider behind the real connection chain): the person sets
the tuning to drop C, runs "Vary with AI" on the guitar, the answer has notes 36 to 39, one candidate waits in Approvals.

**Acceptance Scenarios**:

1. **Given** a drop C song with a distorted guitar, **When** an answer to "Vary with AI" adds guitar notes 36 to 39,
   **Then** the answer is stored as a candidate and waits in Approvals.
2. **Given** the same song, **When** the same answer comes for "Regenerate with AI", for a revision of a candidate, or for
   a part of a full song, **Then** it is accepted there too.
3. **Given** a song opened from a file with a synth bass that plays down to B0, **When** an answer adds a bass note 24,
   **Then** the answer is accepted.
4. **Given** a part of a full song whose answer uses only notes the song allows, **When** the answer is checked, **Then**
   no repair request is sent.
5. **Given** a song in standard tuning, **When** any answer is checked, **Then** the outcome and the reason are the same as
   before this feature.
6. **Given** a candidate with note 36 that waits in the drop C song, **When** it is reviewed or carried to a newer version of
   the song, **Then** it is not refused for its range there either.
7. **Given** an album whose drop C song uses note 36, **When** the album check runs, **Then** it does not report that note as
   outside the part's register.

---

### User Story 2 - A refusal says what is wrong (Priority: P1)

An answer really has a note the instrument cannot play: note 35 in the drop C song. The person reads which part, bar and
beat, which note, and the lowest and highest note of the instrument, instead of "ingest.instrument_range".

**Why this priority**: the person paid for the answer and must be able to decide what to do next.

**Independent Test**: the same window; the answer has note 35; the dialog's status names the note, the range and the place.

**Acceptance Scenarios**:

1. **Given** a drop C song, **When** an answer adds guitar note 35, **Then** it is refused, and the dialog names the
   guitar, the bar and the beat, the note (35, B1) and the range C2 to E6 (36 to 88).
2. **Given** an answer that puts a note on top of an identical one, **When** it is refused, **Then** the dialog names the
   track, the place and the pitch.
3. **Given** a revision of a candidate, **When** its answer is refused, **Then** the revision's state and its line in the
   list of requests say the reason in words.
4. **Given** a variant whose answer is refused, **When** the person looks at its row, **Then** the row says the reason in words.
5. **Given** two identical notes that the song already has, **When** an answer changes only the loudness of one of them,
   **Then** the answer is not refused as a doubled note.

---

### User Story 3 - A refused answer that was paid for is not lost (Priority: P1)

After the refusal the person opens "AI activity" and finds the refused answer: when, for which part, why, and its notes.
It is still there after closing and opening the song. Nothing was sent again.

**Why this priority**: the notes were paid for. The person may enter the good ones by hand, or see that the request was wrong.

**Independent Test**: after the refusal in the window, the AI activity view lists the answer with reason and notes; a new
window on the same song folder lists it too, and the MOCK provider has received one request in all.

**Acceptance Scenarios**:

1. **Given** a refused paid answer, **When** the dialog shows the refusal, **Then** the answer is already stored in the
   song, and the dialog says that it is kept and where to find it.
2. **Given** an action with three requests whose first answer is refused, **When** the second request is sent, **Then** the
   refused answer is already stored; the other answers are stored as candidates as before.
3. **Given** the song is closed and opened again, **When** the person opens AI activity, **Then** the refused answer is
   listed with its reason and notes, and no request has been sent.
4. **Given** the song cannot be written, **When** a refused answer cannot be kept, **Then** no further request of that
   action is sent and the action ends with the store's error.
5. **Given** an older song without such records, **When** it is opened, **Then** AI activity shows no refused answers and
   everything else is as before.
6. **Given** a refused answer whose summary text holds a sentence of the model, **When** the kept record is read, **Then** it
   holds the notes and the program's own reasons, and nothing of that sentence.

---

### Edge Cases

- A picked bass (program 34) in standard tuning may already go down to B0. Choosing drop D (lowest note D1) does not make
  the check stricter: a note that was accepted before stays accepted.
- Drums and programs without a catalogued range of their own are never refused for their range, as before, also in a tuned song.
- An answer with several faults: the dialog names the first three in words and the number of the others; the kept record
  has up to 20 reasons. The same sentence is said once (two faulty notes of one beat).
- An answer whose notes cannot be read (it does not have the agreed form): the reason is kept and the record says that no
  notes could be read. The answer's own words are not stored; conversation text is stored only by the encrypted transcripts,
  which the person switches on. The same holds for an answer that the safety checks refuse before its notes are read.
- An answer that changes nothing: refused as before, with the reason "the answer changes no note".
- An offline engine whose proposal is refused: its reason is shown in words; it is not listed under refused AI answers,
  because nothing was paid and the engine can make it again.
- A change of loudness only, on a note that already has an identical twin in the song, is not a new doubled note.
- Many refused answers: the view shows the newest 20 and counts the older ones; all stay stored. A row lists up to 64 notes in
  words and the number of the others; the record holds all notes of the answer.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The range check of an AI answer MUST use the range of the track's instrument in this song: the song's low
  tuning, or the wider range of a synth bass in a song opened from a file, when the song has one.
- **FR-002**: The check MUST never refuse a note that it accepted before this feature. Where the usual range and the
  song's range differ, a note inside either is accepted.
- **FR-003**: Notes outside both MUST still be refused with the code used today, and the reason MUST name the instrument,
  the note and the allowed range of this song.
- **FR-004**: The same check MUST hold on every route that judges an answer: contextual actions (Vary and Regenerate),
  revisions of a candidate, variants, the parts of a full song, and the later checks when a candidate is reviewed, merged
  or carried to a newer version.
- **FR-005**: A part of a full song MUST NOT ask for a repair because of a note the song allows.
- **FR-006**: Every refusal shown to the person by a contextual action, a revision or a variant MUST say the reason in
  words: the track, the bar and beat where they are known, and what is wrong. The code stays in the record.
- **FR-007**: A refused answer of a contextual action or a revision that came from a provider MUST be stored in the song
  with its reasons and its notes before the refusal is shown and before a next request of that action is sent.
- **FR-008**: The person MUST find refused answers in the AI activity view: action, part and bars, reason and notes,
  newest first. The refusal text MUST name that place.
- **FR-009**: Nothing MUST be sent again by itself: not after a refusal and not on opening the song.
- **FR-010**: When a refused answer cannot be stored, no further request of that action MUST be sent, and the action ends
  with the store's error.
- **FR-011**: Only notes that the answer adds, moves or re-pitches MUST count for the doubled note rule.
- **FR-012**: The album check of the parts' registers, which knows the song, MUST use the same range of the song.
- **FR-013**: The range lookups that building a song uses MUST stay as they are: a plan gives the same notes as before.
- **FR-014**: The stored answer MUST NOT contain the answer's own words, keys or addresses: only codes, the program's own
  sentences, track names of the song and note numbers. A track name that the song does not have is not repeated; the record says
  "a track that this song does not have".

### Key Entities

- **Range of a track in its song**: lowest and highest note, and the instrument's name; none for drums and unknown programs.
- **Refused answer**: the action or revision it belongs to, the time, the code, the reasons in words, the notes (added,
  changed, removed) or the statement that none could be read, the model that served it, and whether it was a MOCK.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a drop C song 4 of 4 guitar notes 36 to 39 are accepted on 4 of 4 routes (Vary, Regenerate, revision, part
  of a full song); before, 0 of 4.
- **SC-002**: With the old lookup put back (planted fault), the tests of all four routes and the repair test fail.
- **SC-003**: For a song without tuning and not opened from a file, 128 of 128 pitches on every catalogued program give the
  same outcome and the same text as before.
- **SC-004**: For every tuning and every catalogued program, no pitch that was accepted before is refused.
- **SC-005**: After a refusal in the window: 1 request sent, 1 refused answer listed with all its notes, 0 candidates; after
  reopening: still 1 request, 1 refused answer.
- **SC-006**: The committed plans of the plan language's version check build to the same MIDI bytes as before.

## Assumptions

- **What a person can reach today.** "Vary with AI" and "Regenerate with AI" are reachable in the studio with a connected
  model; the tests go that way. The revision panel is in the window, but no product code gives it a provider yet, so its test
  sets a scripted sender and then goes through the panel. Full songs written by a model run only from the developers' tool;
  `compose` in the command line and over MCP works offline, and such songs have standard tuning. The full-song route is
  therefore tested at the workflow with scripted answers. Variants from a provider have no product sender either.
- Candidates are only songs that can be approved. A refused answer is not one, so it is stored as a record of its own beside
  the action, not in Approvals.
- The refused answer can be read, not applied. Taking its good notes over with one press is a new capability with its own id.
- The request still does not tell the model the allowed range. That would be a change of what is sent, with its own id.
- The reasons and notes are the person's musical work and go with the song into its backup and archive, like candidates.
- Old songs have no such records; no migration is needed.
- Tests use MOCK providers only; nothing is sent.
