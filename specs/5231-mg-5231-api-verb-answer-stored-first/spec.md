# Feature Specification: The answer of a Claude API request of the AI verbs is stored before it is used

**Feature Branch**: `feat/mg-5231-api-verb-answer-stored-first` (ledger id MG-5231, spec folder `specs/5231-mg-5231-api-verb-answer-stored-first`)

**Created**: 2026-12-27

**Status**: Draft

**Input**: MG-5231 (MONEY and LOST WORK; first of the five parts split from MG-4666, research.md section 6 at 51782f6fb7).
Ruling of 25 Dec: every paid route names where its answer is stored before it is used. Acceptance: AC-1 the answer is in a
file beside the call record before it is shown; AC-2 a kill after the answer arrived and before it was used brings it back
on reopening, and it is not sent again; AC-3 a planted fault that shows first turns the kill test red.

## Background (facts at main 06b817af03 with MG-5240 ca42fe2193; code places in plan.md)

- The AI verbs (Create, Ask, Section edit, Global change) can send through the Claude API. Each request has an opening line and
  a closing line in the song's call record (`claude-api/projects/<song key>/calls.jsonl`, in the application data folder,
  outside every song). The record holds no text of a request or an answer.
- The answer itself lives only in the window (plus an encrypted copy in the song's transcripts when the person turned that
  on). If the studio stops after a paid answer arrived and before the person used it, the answer is gone; the record shows
  only that the call was made.
- The Claude Code route of the same panel writes its answer to a file first (`replies/call-N.txt`), and the panel's answer
  area then says "The full reply is saved in <file>." and does not warn about losing it.
- Generate > Compose keeps each paid plan in a file before it is checked (MG-4802, "Kept AI plans"): an answer not used yet is
  offered again; a used one is marked by renaming its file.

## Clarifications

### Session 2026-12-27

Autonomous run: each answer is the writer's careful default (lead decision, reversible), not an answer of the owner.

- Q: Where is the answer stored? → A: In a folder `replies` beside the song's call record, one file per call named after the
  call (`api-call-<n>.txt`), holding exactly the bytes that came. A file that is there is never replaced: a second file gets
  the next free name (`api-call-<n>-2.txt`, ...). Same folder rule as the Claude Code route; no second store.
- Q: Which answers are stored? → A: Every text that came back from a request that left the computer: a whole answer, a cut-off
  one, one refused by a check, text that came with a failure or before a cancel. They are all paid or may be. A request that
  never left stores nothing.
- Q: When? → A: After the answer arrived and before the call is closed in the record and before the panel shows it.
- Q: What if the file can't be written? → A: Nothing is thrown away and nothing is refused after the fact: the answer is shown
  as today, the answer area says it is only in this window, and closing or a new send asks first (as today).
- Q: When is a stored answer "used"? → A: When its song or edit was applied or kept as a candidate of the song (the panel's
  existing moments), or when it had nothing to apply and has been shown (an answer to Ask, or one in which the AI declined:
  ruling 487, session 2026-12-28). Its file is then marked used by renaming it (`api-call-<n>.used.txt`), as MG-4802 does. A
  rename that fails only means that the answer is offered again.
- Q: What brings it back? → A: The song-opening step that shows MG-4716's notice. A song with stored answers not marked used
  puts the newest into the AI verbs panel's answer area as an answer that wasn't used ("The full reply is saved in <file>. You
  can show or copy it below."), and the status line says how many there are and in which folder. Nothing is sent, booked or
  written by opening.
- Q: Is the request sent again? → A: Never by this feature. Bringing an answer back reads only the file.
- Q: How long does a stored answer stay, and how is it deleted? → A: Until the person deletes it: "Delete" in the answer area
  (asks first, deletes the file), or deleting the song's records of AI exchanges (which today removes the kept song title),
  or deleting the folder by hand. Used answers stay as the record of what was paid for, like the Claude Code route's files.
- Q: Is it in a song archive or a backup? → A: No. The folder lies outside every song, so a song archive, a portable song and
  the song's backups never hold it.
- Q: Does a privacy text change? → A: The guide's sentence "An answer that was not used is only in the window" becomes untrue.
  The new sentence is proposed to the owner in the report and joins only after the owner's own yes (contracts/answer-file.md);
  until then the guide is left as it is and the difference is named.
- Q: What about a song that is only in memory (the New song with AI window)? → A: Its answers are stored too, in the folder of
  its call record (the same key its requests use). Nothing brings them back, because that song never opens; the answer area
  names the file.
- Q: And MG-4803? → A: A neighbour that joins after this feature (order 5240, 5231, 4803, 4666): it writes lines that say how
  an answer was kept and names answered calls at opening. This feature builds none of its choices.

### Session 2026-12-27 (outside reading of MG-4666, F1, relayed by the coordinator)

- Q: How do other parts see that an answer arrived for a call, so that MG-4666 never offers a second paid request for text that
  already lies on the disk? → A: Right after the file is written (or its write failed), the route writes an `answer` line in the
  song's call record: the call id, the state of the text (`whole`, `cut_off`, `refused`), whether it is stored, its SHA-256 and
  its byte count; never the text or a path. The record reader already knows this kind of line (reserved by MG-4803), and the
  keyed resend check already refuses a call that has one. A fingerprint alone was not enough.
- Q: Is a server error (5xx) without text an answer? → A: No. No file, no `answer` line; the reservation stays as MG-5240 says.
- Q: What do MG-4803 and MG-4666 read? → A: MG-4803 reads the `answer` line (arrived, state, stored) for its kept line and its
  opening text; MG-4666 reads it (and the file) before it offers to ask again, so a call with an answer is never offered as
  unanswered. Neither feature's choices are built here.

### Session 2026-12-27 (clarify)

Autonomous run, careful defaults (lead decision, reversible).

- Q: Does saving the answer as a file somewhere else, hiding it or copying it count as using it? → A: No. Only applying its
  song or edit, or keeping it as a candidate of the song, marks it used; the person can still delete it.
- Q: Where does the opening's sentence about brought-back answers go when MG-4716's notice or its status line is there too? →
  A: After them, never in their place: the notice box comes first, then the answer area is filled; in a window that asks no
  questions the sentence is added to the status line after what is there (as MG-4716 does).
- Q: Is an answer brought back at opening marked used when the person applies it then? → A: (Replaced on 2026-12-28.) It can't
  be applied in this feature. It can be shown, copied, saved or deleted; applying it is MG-5284.

### Session 2026-12-27 (ruling 467 of the coordinator)

- Q: Which earlier contracts does this replace? → A: MG-3939 ("the route stores the reply nowhere") and MG-4260 FR-010 ("an
  answer that was not used is only in this window") are replaced by this feature for the Claude API route of the AI verbs. Their
  spec folders are not edited; their tests move to the new contract in this feature's diff. Because this is a privacy change,
  the feature joins main only after the owner's own yes to keeping these answers as plain text and to the guide sentence.
- Q: Is the file plain text? → A: Yes, the answer exactly as it came, as on the Claude Code route; the guide sentence says so.
  It claims no more than is true about whole-computer backups or synced folders: the file is in no song archive or song backup.
- Q: What if `replies` can't be made or written? → A: Before a send: nothing is sent, with a true sentence (as MG-4802 does).
  After the answer came (the write fails then): the window keeps it and closing asks, as before.
- Q: The AI verbs panel is built late in the studio window. → A: When it is first built for a song, it puts the newest unused
  answer in its answer area too, once. The status line alone isn't enough for a paid answer.
- Q: How long do used answers stay? → A: Until the person deletes them: Delete in the answer area removes the answer's file
  (used or not), deleting the song's AI exchanges removes all of them, or by hand. Nothing deletes them by time.

### Session 2026-12-27 (outside reading of the spec, closeout/judge-5231-spec.md at 8de61947c5, six faults accepted)

- Q: Songs without a workspace share the key `studio-song`. → A: Answers stored under that key are never put back into a song;
  the opening only names their folder. (A copied song folder keeps its workspace id, so both copies see the same answers; that
  is MG-5251's case.)
- Q: The check before a send? → A: Before the reservation and the provider call: `replies` can be made and a new file can be
  created and removed in it; otherwise nothing is sent, nothing is booked and no line is written. Only a write that fails
  after the answer came leaves the answer in the window.
- Q: A kill between the file and the `answer` line? → A: The keyed resend check also looks in `replies`: a file of that call
  (used or not) means an answer arrived, and the resend is refused. If the folder can't be looked at, that is a refusal too.
- Q: Which answer comes back? → A: The newest whole one, then one whose `answer` line is missing. A refused or cut-off text is
  put in the answer area only when neither waits; shown once, it is marked
  seen (renamed as used) so it does not come back; in a read-only window nothing is renamed. Every other waiting text is
  named in the status line. Delete removes any of them.
- Q: Two panels? → A: Once per opening, the first AI verbs panel that is shown or built takes the answer; another panel of the
  same studio never shows the same file, so it can't be applied twice.
- Known limits: an answer is stored when the provider call returns; a kill during a long or streamed transfer loses the part
  that had arrived (the open-call notice names that call). Studio builds from before gate 9 (before MG-4776, 117a0c3f97) read
  an `answer` line as damaged: their resend check then refuses with "line N ... is damaged" and nothing is sent.

### Session 2026-12-28 (joined with MG-5239 and MG-5268, see converge.md)

- Q: What of an answer that another model gave? → A: It is refused and stored like every other text, as `refused`. Its own
  price is booked after it is stored.
- Q: The song of an applied answer can't be stored after all (the window New song with AI, a refused Apply of a brief). → A: The
  answer counts as not used again, so its used mark is taken back (FR-017).

### Session 2026-12-28 (outside reading closeout/converge-5231-g12.md and ruling 487 of the coordinator)

- Q: When is an answer to Ask used, and one in which the AI declined? → A: As soon as it has been shown. There is nothing to
  apply. It is never offered again as one that the person "didn't use", and it never stands in front of one that really waits.
- Q: What can the person do with an answer that was brought back? → A: Show, copy, save or delete it, and the words say so
  ("You can show or copy it."). Applying it, and the stop between the used mark and the stored song, belong to MG-5284.
- Q: Opening renames nothing (FR-007), yet a refused text is marked once shown (FR-016)? → A: Two steps. Looking for answers when
  a song opens writes nothing. Showing a refused or cut-off text in the panel marks its file, except in a read-only window.
- Q: The person pressed Cancel, but the answer came whole all the same? → A: It is stored as `whole`. Only a text that broke off
  or was stopped at the length limit is `cut_off`.
- Q: Two songs in one studio window? → A: An answer is only given to a panel of its own song. The window New song with AI holds
  its own song, so its panel never gets an answer of the song that is opened beside it.
- Known limit: a whole answer that a check of the panel refused (an unknown part, for example) counts as whole and unused. It
  comes back at every opening until the person deletes it, also in front of an older one. MG-5284.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A paid answer is on disk before the person sees it (Priority: P1)

The person asks the AI verbs something through the Claude API. The answer arrives and is shown. Before it was shown it was
already written to a file beside the song's call record, and the answer area names that file.

**Why this priority**: without the file a crash, a power cut or a closed window loses an answer that was paid for.

**Independent Test**: send once with the scripted stand-in; read the folder before the panel shows the answer.

**Acceptance Scenarios**:

1. **Given** a song with consent and room in the cost limit, **When** the answer arrives, **Then** a file `api-call-<n>.txt`
   beside the song's call record holds exactly its bytes before the call's closing line is written and before the panel shows
   it, and the answer area says "The full reply is saved in <file>."
2. **Given** that answer is shown, **When** the person closes the window or sends again without using it, **Then** the studio
   does not ask about losing it (it is on disk).
3. **Given** the `replies` folder can't be made or written, **When** the person sends, **Then** nothing is sent, nothing is
   booked and the refusal says why. **Given** the file can't be written after the answer came (a full disk at that moment),
   **When** the answer arrives, **Then** it is shown, the answer area says it is only in this window, and closing or a new
   send asks first; the money is booked as before.
4. **Given** text came with a failure, before a cancel, or was refused by a check, **When** it arrives, **Then** it is stored
   the same way, and its `answer` line says `cut_off` or `refused`.
5. **Given** a file of that name is already there, **When** an answer arrives, **Then** that file is left as it is and the new
   answer gets the next free name.

---

### User Story 2 - An answer that wasn't used comes back when the song opens (Priority: P1)

The studio stops (a crash, a kill, the power) after a paid answer arrived and before the person used it. The person opens the
song again; the answer is back in the AI verbs panel, and nothing is sent.

**Why this priority**: AC-2; this is the lost work.

**Independent Test**: a child studio sends, the scripted answer arrives, the child is killed before the answer is used; the
song is opened again in a new studio.

**Acceptance Scenarios**:

1. **Given** a stored answer not marked used, **When** the song opens, **Then** the newest such answer is in the answer area as
   an answer that wasn't used, its file is named, and the stand-in counts 0 requests after the restart.
2. **Given** two or more such answers, **When** the song opens, **Then** the newest whole one is shown and the status line
   says how many there are and names the folder; a refused or cut-off text never hides a whole one. The status line says that
   the newest is shown only when a panel shows it.
3. **Given** the person applied the answer or kept it as a candidate, or it was an answer to Ask or one in which the AI declined
   and it was shown, **When** the song opens again, **Then** it is not brought back (its file is marked used).
4. **Given** the person deleted it in the answer area, **When** the song opens again, **Then** it is not brought back.
5. **Given** the song opens read-only, **When** it opens, **Then** the answer is shown the same way and nothing is renamed or
   written.
6. **Given** the kill came after the answer arrived but before the closing line, **When** the song opens again, **Then** the
   answer is brought back, the call stays in MG-4716's notice as before (its outcome is still not recorded), and its `answer`
   line marks that an answer arrived.
7. **Given** a song without a workspace and answers stored under the shared key, **When** any song without a workspace opens,
   **Then** no answer is put in its answer area; the status line names the folder only.
8. **Given** an answer brought back in one AI verbs panel, **When** a second panel is built, **Then** it doesn't show it.
9. **Given** an answer that just came and can still be applied, and another studio window on the same song marked its file used,
   **When** the person applies or keeps it, **Then** the window says that it was used already in another window and changes
   nothing.
10. **Given** a stored answer without an `answer` line (the kill came between the file and the line), **When** the song opens,
    **Then** it is shown after any whole answer, its status says that whether it came whole can't be told, showing it marks
    nothing, and it stays until the person deletes it.
11. **Given** an answer that was brought back, **When** the person looks at it, **Then** they can show, copy, save or delete it, the
    words say "You can show or copy it", and Apply is off.
12. **Given** the window New song with AI is open, **When** a song with a waiting answer is opened in the same studio window,
    **Then** only that song's own panel gets the answer, and no panel of that song shows an answer of the new song.

---

### User Story 3 - The person controls the stored text (Priority: P2)

**Why this priority**: the stored answer is text of the person's song request; they must know where it is and remove it.

**Independent Test**: delete one answer in the answer area, and delete the song's AI exchanges in the records dialog.

**Acceptance Scenarios**:

1. **Given** a stored answer in the answer area, **When** the person presses Delete and confirms, **Then** its file is gone and
   the song and the call record stay.
2. **Given** a song with stored answers, **When** its records of AI exchanges are deleted, **Then** the song's stored answers
   (used and unused) are deleted with them, and the question before it had said so. After No they all stay.
3. **Given** a song archive or a song backup is made, **When** it is written, **Then** it holds no stored answer.

### Edge Cases

- The answer is empty: nothing is stored (nothing came to lose).
- The `replies` folder is missing: it is made; when it can't be made, the answer counts as not stored (story 1, scenario 3).
- A stored file can't be read when the song opens (locked, damaged): it is not shown; the status line names the file and the
  reason, and nothing else changes.
- A file is in the folder that no closing line names (the studio stopped before the closing line): it is still brought back
  (story 2, scenario 6).
- Two studio windows: a file name is never shared, because each call number is taken under the record's lock and an existing
  file is never replaced.
- The rename to "used" fails: the answer is offered again at the next opening; nothing else changes.
- A song whose call record folder is missing or can't be read: nothing is brought back; MG-4716 and MG-4776 name the record.
- A mock answer (the scripted stand-in) is stored the same way, so that the tests see the real path.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a Claude API request of the AI verbs that left the computer brings back any text, the studio MUST write that
  text, byte for byte, to a new file in the `replies` folder beside the song's call record before the call's closing line is
  written and before the text is shown.
- **FR-002**: A file that is already there MUST NOT be replaced, renamed or changed; the new file takes the next free name.
- **FR-003**: After the file is written, or its write failed, and before the closing line, the call record MUST get an `answer`
  line for the call: its id, the state of the text (`whole`: complete, also when the person had pressed Cancel; `cut_off`: stopped at the length limit, broken off or
  cancelled before its end; `refused`: refused by the outermost checks), whether it is stored, its SHA-256 and byte count. It
  MUST NOT hold the text or a file path. A request that brought back no text (a 5xx without text, for example) gets no file and
  no `answer` line, and its reservation stays as MG-5240 says. A failed `answer` line changes nothing else.
- **FR-004**: The answer area MUST name the file of a stored answer and MUST NOT ask about losing an answer that is in its file.
- **FR-005**: Before a send, when the `replies` folder can't be made or written, nothing MUST be sent and the refusal MUST say so
  truly (code `route.api.answer_folder_unwritable`). When the write fails after the answer came, the answer MUST be shown as
  today, the answer area MUST say that it is only in this window, and closing or a new send MUST ask first. The booking of the
  call MUST NOT change because of it.
- **FR-006**: The file of an answer MUST be marked used by renaming (a) when its song or edit is applied or kept as a candidate
  of the song, and (b) as soon as it has been shown, when it is an answer to Ask (also one that arrived although the person pressed
  Cancel, or although a setting stopped the request) or one in which the AI declined. Saving it
  elsewhere, hiding or copying it does not mark it. A rename that fails changes nothing else. An answer that was brought back
  (FR-007) can be shown, copied, saved or deleted, and the words MUST say no more than that; it can't be applied (MG-5284).
- **FR-007**: When a song opens (every song-opening step that shows MG-4716's notice, writable or read-only), the newest stored
  answer of that song not marked used MUST be put in the answer area as an answer that wasn't used, with its file named; with
  more than one, the status line MUST say how many and name the folder, after MG-4716's notice and status text, never in their
  place. An AI verbs panel built later for that song MUST do the same once when it is first built. Which answer is the newest
  is FR-016's order. Opening the song MUST NOT send, book, settle, close or write anything, and it renames no file; the only
  file that is renamed afterwards is the refused or cut-off text that a panel has shown (FR-016).
- **FR-008**: Nothing in this feature may send or resend a request.
- **FR-009**: Delete in the answer area MUST delete the answer's stored file after a question, also once it is marked used;
  deleting the song's records of AI exchanges MUST delete all the song's stored answers, used or not, and the question before it
  MUST say that they are deleted too, also those that weren't used. Nothing deletes them by
  time: otherwise they stay until the person deletes them.
- **FR-010**: Stored answers MUST NOT be in a song archive, a portable song or a song backup.
- **FR-011**: A new sentence in the privacy guide or a consent text MUST wait for the owner's own yes (contracts/answer-file.md
  holds the proposal). The feature replaces MG-3939's and MG-4260 FR-010's contract for this route and joins main only after the
  owner's yes to plain-text answers and to the guide sentence (ruling 467).
- **FR-012**: Tests MUST use the scripted stand-in only and make no outbound connection; window tests run offscreen.
- **FR-013**: Stored answers, used and unused, MUST stay until the person deletes them (Delete in the answer area, deleting
  the song's AI exchanges, or by hand); nothing deletes them by time. Deleting the song's AI exchanges deletes only this
  route's answer files (`api-call-*`), not other files in the folder.
- **FR-014**: Answers stored under the shared key of songs without a workspace (`studio-song`) MUST NOT be put back into any
  song; the opening names their folder only.
- **FR-015**: The keyed resend check MUST treat a stored answer file of the call (used or not) as an answer that arrived and
  refuse; a `replies` folder that can't be looked at MUST refuse too.
- **FR-016**: The answer brought back MUST be the newest whole one (state `whole`). A file without an `answer` line has a state
  that can't be told: it MUST come after every whole one and before refused or cut-off texts, its status MUST say that whether
  it came whole can't be told, and showing it MUST NOT mark it. A refused or
  cut-off text MUST be shown only when no other one waits, its status MUST say that it is incomplete or was refused and that it
  is shown once, and once a panel has shown it, it MUST be marked seen (renamed as used), except in a read-only window. The
  others MUST be counted in the status line, with their folder.
- **FR-017**: Once per opening, a brought-back answer MUST be shown in one AI verbs panel only: the first one shown or built
  after the opening, also when it is built late. No second panel of the studio shows the same file. A panel MUST only get an
  answer of its own song. Two studio windows on one
  song are two openings: before an answer is applied or kept, it MUST be marked used; when that mark can't be set because
  another window used it already, nothing MUST change and the panel MUST say so; when applying or keeping then fails, the mark
  MUST be taken back.
- **FR-018**: The file MUST be written in full and flushed (with its folder) before the `answer` line says `stored: true`.

### Key Entities

- **Stored answer**: a file `replies/api-call-<n>[-k].txt` beside the song's call record; its bytes are the answer as it came;
  `.used` in its name once used.
- **Answer line**: `event: answer` in the song's call record, read by MG-4803 and MG-4666; call id, state, stored, SHA-256,
  bytes, time. The closing line is unchanged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the kill test, 1 of 1 answers killed before use is back in the answer area after reopening, with 0 requests
  sent after the restart.
- **SC-002**: The stored file equals the answer byte for byte in 100% of the tested kinds (whole, cut off, refused, with a
  failure, before a cancel).
- **SC-003**: A planted fault that shows the answer before it is stored, or stores it after the closing line, turns the kill
  test red (AC-3).
- **SC-004**: 0 files replaced in the test with an existing file of the same name.
- **SC-005**: 0 stored answers in a song archive made in the test, while the answer waits and after it is applied. (After Apply
  the song holds the chart that the answer brought; that is the song itself.)
- **SC-006**: 0 answers to Ask, and 0 in which the AI declined, among the answers offered again after they were shown.

## Assumptions

- MG-4716 and MG-4776 are on main (call record, opening notice, record lock). MG-5240 joins first and changes the same route;
  this branch builds on it.
- The kept-plans store of MG-4802 lies beside the library and holds Compose plans, not AI verb answers; this feature uses its
  pattern (file first, used by renaming, offered again), and the Claude Code route's folder rule, not its folder.
- MG-4803 joins after this feature and adds its lines about how an answer was kept; the used mark of this feature stays on the
  file. MG-4666 joins after MG-4803 and reads the `answer` line before offering to ask again.
- The encrypted transcripts copy is unchanged.
