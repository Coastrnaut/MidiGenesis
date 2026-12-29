# Feature Specification: A stored paid answer is offered again until the person uses or discards it

**Feature Branch**: `feat/mg-5284-answers-offered-again` (MG-5284)

**Created**: 2026-12-28

**Status**: Draft

**Input**: MG-5284 (paid answers, LOST WORK and MONEY), reserved 2026-12-28 after MG-5231: "A stored answer of the AI verbs or of
New song with AI that is not in the song is offered again until the person uses or discards it, also after a stop between the
used mark and the stored song and after a refused or cut-off answer, and never written twice." Ruling 487 gives it two points:
applying an answer that is brought back at opening, and the stop between the used mark and the stored song. The gate-13 join of
MG-4803 adds a third: a stored answer of a new song that was never stored is named by nobody after a stop. The gate-12 reading of
MG-5231 (findings F1, F3, F4, F6, F7) adds the smaller ones.

## Background (facts in the version this starts from: MG-5231, MG-4803 and ruling 450 joined for gate 13)

- Every text that came back from a Claude API request of the AI verbs (Create, Ask, Section edit, Global change) is written to a
  file in the song's answers folder before it is shown (MG-5231). The folder lies in the application data folder, outside every
  song. Its `answer` line in the song's call record says that it came, whole, cut off or refused, and whether it was stored; it
  holds no text.
- When the person applies the answer or keeps it as a candidate, the file is marked used at once (renamed), before the song itself
  is stored. If the studio stops between the two, the answer is in neither place that anyone looks at: the file is marked used, and
  the song never got the change.
- When the song opens, the newest stored answer that wasn't used is put back into the AI panel. It can only be shown, copied, saved
  or deleted; nothing checks or applies it.
- "Discard the answer" lets the answer go without marking its file, so it comes back at the next opening (F3).
- An answer to a question, or one in which Claude declined, is marked used once it was shown (ruling 487). A refused or cut-off
  text is shown once and then marked.
- An answer to a question that came later stands in front of an older Create or edit answer that was never used (F1).
- A whole answer that arrived although the person pressed Cancel is stored as whole (F4); MG-5231 (e954205230) built that already.
- The New song with AI window has a song that is only in memory. Its answers are stored under that song's key, but that song never
  opens again, so nothing offers them. MG-4803 names an answer only when its file could not be written.
- The answer of the opening goes only to a panel of the same song (F7, built by MG-5231), and a panel built later can show an answer
  that another panel already holds (F6).

## Clarifications

### Session 2026-12-28

Autonomous run: each answer is the writer's careful default (lead decision, reversible), not the owner's; new words go to the owner.

- Q: When does an answer count as used? → A: When the song holds it: the candidate is stored in the song, or the applied change is
  stored in the song's folder. Only then is its file marked used. A song that is only in memory doesn't hold it yet.
- Q: How can a stop between the stored song and the used mark be told from a stop before the song was stored? → A: From the song
  itself: a kept candidate names its request, and an applied Create leaves the answer's chart in the song's history (S8 below). At the next
  opening an unused file whose request the song names is marked used and not offered (never written twice); one the song doesn't
  name is offered again.
- Q: Which brought-back answers can be applied? → A: A whole answer of Create, Section edit or Global change, through the same chart,
  scope and lock checks as an answer that came now, the preview and the person's Apply (S6 below). An edit applies only to the song
  as it was when the request was made; if the song changed since, it is refused as today ("the song changed"), and the answer can
  still be shown, copied, saved or deleted.
- Q: What must the studio know for that? → A: The facts listed under S5 below.
  The opening line of each request records them from now on, without any text. An answer of an older request without them can be
  shown, copied, saved or deleted, as today, and the panel says why it can't be applied.
- Q: Does "Discard the answer" mark the file? → A: Yes (what the person presses for it: S7 below). Discarding is the person's choice about that answer, so it isn't offered
  again; the file stays as the record of what was paid for until the person deletes it. "Delete" deletes the file, as today.
- Q: Refused and cut-off texts? → A: As MG-5231 decided: shown once, then marked. They are never offered while an applicable answer
  of the same song waits, and a later refused, cut-off, question or declined answer never hides an older unused one.
- Q: A whole answer that came after Cancel? → A: Stored as whole when the whole answer came (F4).
- Q: Where are a new song's answers offered? → A: In the New song with AI window: when it is made, its panel offers the newest
  unused stored answer of a song that never had a folder, and the status line says how many there are and in which folder. Never in
  a song's panel, and a song's answer never in the New song window (F7).
- Q: What if the same answer could appear in two panels? → A: One stored answer is held by one panel of the studio at a time, also
  a panel built later (F6).
- Q: A read-only window? → A: It offers, shows and lets the person copy or save, but it applies nothing and marks nothing.
- Q: Is anything sent, booked or settled? → A: Never. Offering reads files; the writes are the marks of this feature,
  which rename a file in the answers folder, the lines of S4 below, and the song's own storing when the person applies.

### Session 2026-12-28 (clarify)

Autonomous run: careful defaults (lead decision, reversible), not the owner's.

- Q: What happens when a brought-back Create answer is applied to a song that has notes by now? → A: Exactly what a fresh Create
  answer does with that song: the same preview and the same question before anything of the song is replaced; nothing is replaced
  without the person's Apply.
- Q: Does an unused stored answer stop being offered after some time or some number of openings? → A: No. It is offered until the
  person uses, discards or deletes it; the status line counts all of them, so old ones are never silent.
- Q: Which stored answers count as a new song's? → A: Those whose request's opening line says that no stored song was there (ruling
  450) and whose song was never stored in a folder. Once the New song window stores that song, they are found through the key's `song-stored` mark (S2
  below).
- Q: Are the answers of songs without a workspace (the one shared record of MG-5231 FR-014) put into a panel now? → A: No. They stay
  as MG-5231 left them: counted in the status line with their folder, never put into a song or into the New song window.
- Q: Does "Discard the answer" ask before it lets a paid answer go? → A: No question, because nothing is lost: the file stays in the
  answers folder (marked used) and the panel says where it is. "Delete" keeps MG-5231's question.

### Session 2026-12-28 (outside reading converge-5284-g15.md, ruling 508)

The reader's mending sentences S1 to S8 and M1 to M6; the owner's decisions of ruling 508 where they differ. They replace the answers
above where both speak.

- Q: Is anything kept or taken when a song opens with a brought-back answer (S1)? → A: No. Opening a song never keeps or takes an
  answer; only pressing Apply does. At the opening the studio only checks and shows a brought-back answer; in a read-only window it
  never keeps or takes it (FR-003).
- Q: Under which key are a new song's answers marked (S2)? → A: Under the key of the record they lie in. The New song window's stored
  song gets an id of its own, so the stored song's id is written into the `song-stored` mark of every key whose answers this window
  showed or used: first as "being stored in <id>" before the song is stored, completed after it. At the next start a mark that wasn't
  completed is resolved by looking whether that song exists and holds the answer's chart (FR-009).
- Q: When is a taken file given back (S3, ruling 508)? → A: Only when it is certain that every studio that was running when it was
  taken has ended. When that isn't certain, the file stays taken and the window says so. A claim follows the answer (its key and
  call), not the file name (FR-009, FR-010).
- Q: Which call record lines may this feature write (S4, ruling 508)? → A: MG-4803's kept line (`in_song`, `file`, `dropped` or
  `told`) for the answer's call, in the record of the key it lies in, and the closing line of that call when it has none. A booked
  call with a kept line leaves the open list, also when its file is stored; its amount stays booked (ruling 498). Nothing sends,
  resends, books or settles (FR-012, FR-014).
- Q: What does the studio record about a request (S5)? → A: The verb; the branch id; for an edit the base revision; for a Section edit
  the occurrence, the lane codes and the first and last tick; for a Global change the names of the permitted fields; for Create the
  dialect. Codes and numbers only, no word the person wrote (FR-004).
- Q: Is the person's sentence stored so that a brought-back answer can be checked (S6, ruling 508)? → A: No: that would be more of the
  person's text on the disk. The request is built from the recorded facts and the song at the base revision, without a sentence and
  without a question. The answer is shown with its kind, place and time, never with the text now in the box. An answer that can't be
  checked without the sentence is only shown, copied, saved or deleted, never applied (FR-003).
- Q: What does the person press to discard a stored answer (S7)? → A: Cancel of the result, and the answer area's own "Put aside",
  count as discarding. A new Send, closing the window and closing the studio don't; the answer is offered again (FR-006).
- Q: When does the song hold an answer (S8, ruling 508)? → A: When it names its request: the call and the request's sha256 are both
  equal; or, for Create, when a version of the song's history (any version, not only the newest) holds the chart, byte for byte. A
  discarded candidate still counts as held (FR-002, FR-005).
- Q: What of F4 and F7 (M1)? → A: MG-5231 (e954205230) built both; here only a guard test.
- Q: Does every part of the studio know the taken name (M2, ruling 508)? → A: Yes: `.taken.txt` is known wherever an answer's name is
  read, so "Delete all records" removes a taken answer's text, and the money checks that look for an answer on disk see it (FR-015).
- Q: Where does an answer that the chart check refuses stand (M3)? → A: The order is decided after the check. An answer that the check
  refuses is shown with the reason when no usable answer waits, and never stands in front of one (FR-007).
- Q: The brief part of the panel sends with Create over the same transport (M4)? → A: Its requests are recorded as `brief` and their
  answers are only shown, copied, saved or deleted (FR-004).
- Q: Where does the outcome line of a brought-back answer go (M5)? → A: To the key it lies in; that line is allowed (FR-016).
- Q: Which model is named on a brought-back answer? → A: The one on the request's opening line; if it can't be read, the candidate
  says "not recorded" (FR-003).

### Session 2026-12-28 (second outside reading, converge-5284-g15.md "Second reading", N1 to N10)

They replace the answers above where both speak (S2's "showed or used", S4's closing line, S6's "only shown" for an answer that needs
the sentence, M2's `.taken.txt`).

- Q: May a studio that never sent take an answer (N1)? → A: It marks itself as running first; if it can't, it doesn't take the answer
  and says so; the take time is never earlier than that mark (FR-009).
- Q: May the studio that took an answer give it back itself (N2)? → A: Yes, at once, when its Apply failed or its window closed
  without storing; the rule of ruling 508 is for an answer that someone else finds taken (FR-009).
- Q: Which branch counts for a new song's answer (N3)? → A: None is compared for Create: it applies to the New song window's song, or
  to the main branch of the song its mark names. A new song's Section edit or Global change is only shown, copied, saved or deleted
  (FR-003, FR-002).
- Q: How does the next start find "song <id>" (N4)? → A: It looks for the id in the songs folder and among the recent songs; found
  with the answer's chart, the mark is completed; found without it, or not found, the answer is offered. The mark is written for the
  key of the answer that went into the stored song and for the window's own key (FR-009).
- Q: When is a fresh edit answer taken (N5)? → A: Before its candidate is stored, as today; a brought-back one only on Apply. The
  opening checks unused files as well as taken ones against the song (FR-002, FR-003).
- Q: Is a closing line written, and what does Cancel write (N6)? → A: No closing line; Cancel writes `dropped` everywhere (FR-014).
- Q: What of checks that need the sentence (N7)? → A: Shown as not checked; that alone never turns Apply off. A candidate kept from a
  brought-back answer names the opening line's call and sha256 (FR-003).
- Q: What does "applicable" mean (N8)? → A: Also: the branch is the open one, and for an edit the song is unchanged since its base
  revision (data-model.md).
- Q: Where is the take time (N9)? → A: In the name, `api-call-<n>[-k].<ms>.taken.txt`, one rename; no readable time: stays taken.
- Q: The smaller points (N10)? → A: A taken new-song answer is shown there with the reason (contract); a Question in a read-only
  window gets neither the used mark nor `told`; the contract's "nothing written" row is for answers that can be applied; plants wait
  for the owner's own yes.

### Session 2026-12-28 (third outside reading, converge-5284-g15.md "Third short reading", V1 to V4)

- Q: Does this studio count when a taken new-song answer is found (V1)? → A: Yes. Every studio that was running at the take time
  counts, this one included, so a second New song window never gets back an answer the first still holds (FR-009, US3 scenario 4).
- Q: What names one answer when a call number comes again (V2)? → A: Its key and its own name, the call and the number after the
  dash. A file gets a request's state and facts only when its text's sha256 equals the sha256 on that request's answer line;
  otherwise they are unknown (FR-010, FR-004).
- Q: Is a taken name without a readable time known (V3)? → A: Yes; its take time is unknown and it stays taken, and "Delete all
  records" removes it (FR-015).
- Q: What if the rename is refused, and does the running mark guard a song with a folder (V4)? → A: A refused rename has its own
  answer and the window says the answer can't be used right now. The running mark is for a new song's answer; a song with a folder
  is guarded by its lock, so there a failed mark or rename never stops the answer being kept or applied (FR-009).
- Q: What if the song or the songs folder is there but can't be read? → A: The mark is left as it is, the answer is shown, Apply is
  off and the window says why (FR-009).

### Lead decisions during implement (2026-12-28, the coordinator's yes, reversible)

- Rank order of the opening's offer: an answer that can be applied first, then one whose facts are unknown, then one that can't be
  applied (shown with its reason), then the rest (questions, refused or cut-off texts).
- A kept brought-back candidate names its provider "Claude API", the recorded model (or "not recorded"), its call and the recorded
  request hash, never one of the rebuilt request.
- The stops of User Story 2's window tests (T019) are played in the test process with the route's own calls, without a panel.
- No sentence is stored, so a brought-back request is rebuilt with a fixed sentence that names no part. That sentence is never sent
  (Send stays off while the answer is shown, and Apply clears the request) and never shown as the person's words (not in the text
  to send, the status line, the preview, a kept candidate's note or the song's history; the candidate is named "Answer <call>
  brought back"). If either could ever happen, the panel says instead that the request's text wasn't kept. Test:
  `stoodInSentenceNeverShownOrSent`.
- A panel's claim on a stored answer ends when that panel lets the answer go: a new answer, Cancel, Put aside, the panel closing
  (also while its deletion is still queued) or being deleted; no longer at each opening. Test: `closedPanelNotYetDeletedLetsGo`.
- Plan correction: the brief part's change is in src/gui/brief_editor.cpp, not ai_proof_e_panel.cpp.
- Known limit (outside reader's point 9, FR-009, which now says the same): the New song window offers a new song's answers only while
  the Claude API is the chosen AI and usable; with Claude Code, a local model or no usable API it says nothing about them. They wait in their folder and
  are offered the next time a New song window opens with the Claude API. Follow-up: name their count and folder in that case too
  (new words for the owner).
- Known limit (outside reader's point 11, FR-002): whether a song holds a Create answer is looked for in the newest 1000 versions
  of the branch, not in every version; a Create behind more than 1000 later versions can be offered again, and applying it
  would replace the song after the same question as any Create. Its time at the opening and at Apply is not measured yet (T030).
- Outside reader's point 13 waits (coordinator): "Save the song" after a failed store applies the answer without taking it again.
- Ruling 517 stands: Cancel in the New song window puts the offered answer aside, as anywhere else.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A brought-back answer can be applied (Priority: P1)

The studio stopped after a paid Create or edit answer arrived. When the person opens the song again, the answer is back, and the
person can review and apply it through the same chart, scope and lock checks as an answer that came now, without paying again.

**Why this priority**: today the paid work comes back but can't be used; the person can only copy it.

**Independent Test**: send with the scripted stand-in, stop the program after the answer arrived, open the song, apply.

**Acceptance Scenarios**:

1. **Given** a whole Create answer brought back at opening, **When** the person presses Apply, **Then** it goes through the chart check
   and the preview of a fresh answer, the song is made, and nothing is sent.
1a. **Given** a brought-back answer, **When** the song opens, **Then** nothing is kept or taken: the song and the answer's file are
   unchanged until the person presses Apply.
2. **Given** a whole Section edit answer brought back and the song unchanged since the request, **When** the person applies it,
   **Then** the edit is applied to the same bars, under the same locks.
3. **Given** the same and a song that changed since, **When** the song opens, **Then** that is said beside the answer and Apply is
   off; nothing is written, and the answer can still be shown, copied, saved or deleted.
3a. **Given** an answer made for another branch than the one open, or for a branch that is gone, **When** the song opens, **Then**
   that is said and Apply is off.
4. **Given** an answer of a request made before this version, **When** it is brought back, **Then** the panel says that it can be
   shown, copied, saved or deleted but not applied, and why.

---

### User Story 2 - A stop between the stored song and the used mark loses nothing and writes nothing twice (Priority: P1)

**Why this priority**: today a stop at that moment loses a paid answer without a word, and a fix that only offered it again
could apply it twice.

**Independent Test**: plant a stop before the song is stored and one after it, open the song each time.

**Acceptance Scenarios**:

1. **Given** an applied answer and a stop before the song was stored, **When** the song opens, **Then** the answer is offered again.
2. **Given** an applied answer and a stop after the song was stored and before the file was marked, **When** the song opens,
   **Then** the file is marked used, the answer is not offered, and the change is in the song once.
3. **Given** a candidate kept from an answer and the same two stops, **Then** the same holds for the candidate.
4. **Given** a candidate of an old request whose call number came again after a new cost record, **When** the song opens, **Then**
   the new answer with that number is still offered (the request's sha256 differs).

---

### User Story 3 - A new song's answer is not lost (Priority: P1)

**Why this priority**: Create in the New song with AI window is the first paid action most people use; after a stop its answer is
named by nobody.

**Independent Test**: Create in the New song window, stop before the song is stored, start the studio and make the window again.

**Acceptance Scenarios**:

1. **Given** a stored answer of a new song that was never stored, **When** the New song with AI window is made, **Then** its panel
   offers the answer, the status line says how many such answers there are and in which folder, and nothing is sent.
2. **Given** that answer applied and the new song stored in its folder, **When** the studio starts again, **Then** it is not offered,
   neither in the New song window nor in the stored song.
2a. **Given** a stop between storing the new song's folder and completing its mark, **When** the studio starts again, **Then** the
   mark is resolved against that song, and the answer is offered nowhere if the song holds its chart.
3. **Given** a song's own panel, **When** the studio opens that song, **Then** no answer of a new song appears there, and no answer
   of that song appears in the New song window.
4. **Given** a new song's answer taken by a New song window of a studio that still runs, **When** a second studio (or a second New
   song window) is made, **Then** the file stays taken, the window says that another studio window may be using it, and it is only
   shown there.

---

### User Story 4 - What the person discarded stays discarded, and nothing hides an unused answer (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an answer the person discarded (Cancel of the result, or Put aside), **When** the song opens again, **Then** it is not
   offered; its file is still there.
2. **Given** an older unused Create answer and a newer answer to a question, **When** the song opens, **Then** the Create answer is
   offered.
3. **Given** a whole answer that arrived after Cancel, **When** the song opens, **Then** it is offered as whole and can be applied
   (built by MG-5231; a guard test here).
3a. **Given** a whole answer that the chart check refuses and an older usable one, **When** the song opens, **Then** the usable one is
   offered; the refused one is shown with its reason only when no usable answer waits.
4. **Given** an answer held by one panel, **When** another panel of the same studio is made, **Then** that panel doesn't offer it.

### Edge Cases

- The song's record that names requests can't be read: the answer is offered, never marked (offering twice is safer than losing it);
  applying it again is refused when the song shows the same change (FR-005).
- The file can't be marked after the song was stored: the next opening marks it (US2).
- The file vanished, or can't be read: named as MG-5231 does; nothing is offered.
- Several unused answers: the newest applicable one is offered; the status line counts all of them.
- The person opens a read-only window: offered and shown; Apply is off and says why.
- A new song's answer stops being one when its key's `song-stored` mark is complete. The stored song has another id, so its answers
  are found through that mark.
- Two studio windows open the same song: the second opens it read-only, so one stored answer is applied once at most (MG-5231's
  take-for-use stays). The New song window has no such lock: FR-009's give-back rule covers it.
- The answer is applied while its file is gone: the song still stores it; the mark fails harmlessly.
- A new song's answer applied in the New song window, and the window closed without storing the song: the panel that took it
  gives it back at once (N2). After a stop instead, it is given back and offered by the next New song window once FR-009's
  give-back rule allows.
- The studio can't mark itself as running when the person presses Apply: nothing is taken, and the window says so (N1).
- A taken file whose take time can't be read stays taken (N9), and "Delete all records" still removes it (V3).
- A second New song window of the same studio finds the first window's answer taken: it stays taken while this studio runs (V1).
- The rename at Apply is refused although the file is unused: nothing is taken, and the window says the answer can't be used right
  now (V4).
- A fresh edit of a song with a folder whose mark or rename fails: the candidate is stored as today, and the next opening finds the
  answer held (V4).
- An old `api-call-7.txt` lies beside a new `api-call-7-2.txt` after a lost record: only the file whose text matches the answer
  line's sha256 gets the request's facts; the other's facts are unknown, so it can't be applied (V2).
- The song a mark names, or the songs folder, is there but can't be read: the mark stays, the answer is shown, Apply is off, and
  the window says why.
- The `song-stored` mark can't be read: the answer is shown with Apply off and the reason.
- A new song's call record is missing or damaged: its answers aren't offered; the status line says how many there are and in which folder.
- An older version of the studio doesn't see a taken file; the newer one finds it again.
- A call number repeats after a new cost record: an old candidate with that number doesn't count as holding the new answer, because
  the request's sha256 differs (FR-002).
- The mark failed after the store and the person then edited the song: the answer is still held, because any version of the song's
  history on that branch counts (FR-002).
- An answer of the brief part of the panel: recorded as `brief`, only shown, copied, saved or deleted.
- A plain Cancel of a fresh stored answer counts as discarding (FR-006): MG-4803's line `dropped` is written (N6), the call leaves the open
  list (ruling 498), its amount stays booked, and the answer isn't offered again.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A stored answer MUST be marked used only after the song holds it: its candidate is stored in the song, or the applied
  change is stored in the song's folder. A song that is only in memory doesn't hold it.
- **FR-002**: At every opening of a writing window, a stored answer that isn't marked used (unused or taken), and that the song
  holds, MUST be marked used and not offered: the opening checks unused files as well as taken ones against the song (N5). The song holds it when a kept candidate names its request (the call and the request's sha256
  are both equal; a discarded candidate still counts), or, for Create, when a version of the song's history on that branch (any
  version, not only the newest; for a new song's Create, the main branch of the song its mark names, N3) holds the answer's chart,
  byte for byte. One the song doesn't hold MUST be offered again, with no
  limit of time or openings, until the person uses, discards or deletes it, once FR-009's give-back rule allows.
- **FR-003**: At the opening the studio MUST only check and show a brought-back answer. For a brought-back answer it keeps a candidate, or
  takes the file, only when the person presses Apply; a fresh edit answer is taken before its candidate is stored, as today (N5); in
  a read-only window never. A brought-back whole answer of Create, Section edit or Global change
  MUST be applicable through the same chart, scope and lock checks, preview, question before replacing the song (Create) and Apply as
  an answer that came now. Its request is built from the recorded facts (FR-004) and the song at the base revision, without a
  sentence and without a question; the person's sentence is not stored. What needs the sentence (the part it named, its musical
  intent) is shown as not checked; that alone never turns Apply off (N7). A candidate kept from a brought-back answer names the call
  and the sha256 of the opening line, never those of the rebuilt request (N7). The answer is shown with its kind, place and time, never with the text now in the box; the
  candidate's label says "Answer <call> brought back". The model named is the one on the request's opening line, or "not recorded".
  An edit whose song changed since, or whose branch isn't the one open or is gone, MUST be said at the opening beside the answer,
  with Apply off; nothing is written, and the answer stays. For a Create answer of a new song the branch isn't compared: it applies
  to the New song window's song, or to the main branch of the song its mark names. A Section edit or Global change of a new song
  that was never stored is only shown, copied, saved or deleted (N3).
- **FR-004**: The opening line of each request MUST record: the verb; the branch id; for an edit the base revision; for a Section edit
  the occurrence, the lane codes and the first and last tick; for a Global change the names of the permitted fields; for Create the
  dialect. Codes and numbers only, no word the person wrote. The brief part's requests MUST be recorded as `brief`, and their answers
  are only shown, copied, saved or deleted. An answer whose request lacks the facts MUST be offered for showing, copying, saving and
  deleting only, and the panel MUST say why it can't be applied. A resend's opening line MUST carry the facts of the opening line of
  the call it resends, so that its answer can be applied as well (third reading, low point). A request counts as having its facts only
  when its opening line holds every fact its verb needs by the list above (Create: branch and dialect; Section edit: branch, base
  revision, occurrence, lanes and ticks; Global change: branch, base revision and fields); a Question or the brief part needs none,
  and is never applied (third reading, low point).
- **FR-005**: Applying a stored answer MUST never write the same change twice: when the song already holds it (FR-002's test),
  applying or keeping it again is refused with the reason.
- **FR-006**: Cancel of the result, and the answer area's own "Put aside", MUST count as discarding: the file is marked used without a
  question, and the panel says where the file stays. A new Send, closing the window and closing the studio don't; the answer is
  offered again. "Delete" deletes it after MG-5231's question (unchanged). Neither a discarded nor a deleted answer is offered again.
- **FR-007**: Answers to questions and answers in which Claude declined stay marked used once shown (ruling 487); refused and
  cut-off texts stay shown once and then marked (MG-5231). The order is decided after the check: none of them, and no answer that the
  chart check refuses, MUST be offered while an applicable unused answer of the same song waits, and none MUST hide an older unused
  answer. An answer that the check refuses is shown with the reason when no usable answer waits.
- **FR-008**: A whole answer that arrived although Cancel was pressed MUST be stored and treated as whole. Built by MG-5231
  (e954205230); here only a guard test.
- **FR-009**: When the New song with AI window is made while the Claude API is the chosen AI and can be used, its panel MUST offer
  the newest unused stored answer of a new song (one whose request's opening line says no stored song was there and whose key has no
  completed `song-stored` mark), and the status line MUST say how many there are and in which folder the first one lies; an answer
  file that can't be opened is named with its folder and the reason. With another AI chosen, or no usable Claude API, the window
  says nothing about them and they wait in their folder (the known limit of point 9 in the lead decisions). Every mark, rename and record line goes to the key the answer lies in. The stored
  song's id MUST be written into the `song-stored` mark of the key of the answer that went into the stored song, and of the
  window's own key: first as "being stored in <id>" before the song is stored, completed after it. The next start looks for the id
  in the songs folder and among the recent songs. Found with the answer's chart: the mark is completed. Found without it, or not
  found in either: the song wasn't stored, and the answer is offered (N4). No path stands in the mark. Before it takes an answer, the
  studio marks itself as running. If it can't, it doesn't take the answer and says so. The take time is never earlier than that mark
  (N1). A taken file that someone else finds taken MUST be given back only when it is certain that no studio that was running when
  it was taken still runs, this studio included (V1); when that isn't certain, it stays taken and the window says so (ruling 508). The panel that took the
  answer may give it back at once, when its Apply failed or its window closed without storing (N2). The running mark holds for a new song's answer. For a song with a folder, a failed mark or rename never stops the answer from being
  kept or applied; the next opening finds it held (FR-002) (V4). When the song a mark names, or the songs folder, is there but can't
  be read (damaged, in use, drive not connected), the mark MUST be left as it is and the answer shown with Apply off and the reason.
  The songs folder that is set but isn't there, and a recent song whose drive isn't there, count as can't be read. A recent song that is missing from a drive that is there counts as not found.
  Answers of songs without a workspace (MG-5231 FR-014) stay counted only. A new song's answer MUST never
  be offered in a song's panel, and a song's answer never in the New song window.
- **FR-010**: One stored answer MUST be held by at most one panel of a studio at a time, also by a panel made later. A claim follows
  the answer (its key and its own name, the call and the number after the dash, V2), not the file's present name.
- **FR-011**: A read-only window MUST offer and show, and MUST NOT apply or mark. A taken answer is shown there as taken by
  another window or left by a stop, never applied, and its file keeps its name.
- **FR-012**: Nothing in this feature may send, resend, book or settle a request; the only call record lines it writes are those of
  FR-014 and FR-016. The call record MUST hold no text of a request or an answer and no path (MG-4803 FR-008).
- **FR-013**: Tests MUST use the scripted stand-in only, make no outbound connection, and stop the program for real at the planted
  points.
- **FR-014**: When a brought-back answer is held by the song, saved to a file, or discarded, the studio MUST write MG-4803's line
  (`in_song`, `file` or `dropped`) for its call, in the record of the key it lies in; a Question or a declined answer gets `told` once
  it was shown; in a read-only window a Question is shown but gets neither the used mark nor `told` (N10). No closing line is
  written: ruling 508 allowed one, and it is left out, since the kept line already takes the call off the open list (N6). A booked call with such a line leaves the
  open list, also when its file is stored; its amount stays booked (ruling 498).
- **FR-015**: The taken name MUST be known wherever an answer's name is read: "Delete all records" removes a taken answer's text, and
  the checks that look for an answer on disk before a resend, a give-back of amounts or a store see it. This holds also for a taken
  name whose take time can't be read (V3).
- **FR-016**: The outcome line of a brought-back answer MUST go to the key it lies in.

### Key Entities

- **Stored answer**: a file in the answers folder of the key its record lies in, named after its request; unused, taken (by a window
  about to keep or apply it, or left so by a stop, with the time it was taken), or marked used. It carries its key and its own name
  (call and the number after the dash); a request's state and facts belong to it only when its text's sha256 matches (V2).
- **Request facts**: on the opening line, the facts of FR-004; codes and numbers, no text.
- **Song-stored mark**: per key, "being stored in <id>", then completed; it ends the key's answers being a new song's.
- **Song's record of an answer**: the line in the song's own record that names the request a kept candidate or an applied change came
  from.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100 % of the tested stops between an answer's arrival and the stored song (Create, Section edit, Global change,
  New song window), the next opening offers the answer, with 0 requests sent.
- **SC-002**: In 100 % of the tested stops after the stored song and before the mark, the change is in the song exactly once and the
  answer is not offered.
- **SC-003**: 100 % of brought-back whole answers whose song is unchanged and that can be checked are applied with one press of Apply,
  the same as a fresh one; 0 are kept or taken at the opening.
- **SC-004**: 0 discarded answers are offered again; 0 newer question, declined, refused or cut-off answers hide an older unused one.
- **SC-005**: 0 bytes of request or answer text and 0 paths in the call record in every test.

## Assumptions

- MG-5231's answers folder, its used mark by renaming and its take-for-use between windows stay; this feature only moves the mark
  after the stored song and adds the checks above.
- A kept candidate already names the request it came from in the song's own record; an applied Create doesn't, and the chart in the
  song's history tells it (research R2). No song data format changes.
- Depends on MG-5231 (answers folder; F4 and F7 already built), MG-4803 (kept lines), ruling 498 (a booked call with a kept line
  leaves the open list), MG-5277 (which studios run; give-back of amounts) and ruling 450 (`no_stored_song`).
- Predecessor: MG-5306 (a running studio stays marked as running for as long as it runs). Ruling 508 gives a taken answer back
  only when every studio of that time certainly ended, and that rests on the same running mark; this feature's code waits for it.
- Words shown to the person are defaults for the owner, listed in the contract; they change no behaviour.
- The Claude Code route keeps its own files (MG-4610) and is outside, as are the AI actions that keep answers in the song's task
  record.
- MG-4803's notice names only answers whose file could not be written; this feature handles answers whose file is there.
