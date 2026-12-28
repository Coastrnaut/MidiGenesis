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
- A whole answer that arrived although the person pressed Cancel is stored as cut off (F4), so it can never be applied.
- The New song with AI window has a song that is only in memory. Its answers are stored under that song's key, but that song never
  opens again, so nothing offers them. MG-4803 names an answer only when its file could not be written.
- The answer of the opening can go to the New song window's panel (F7), and a panel built later can show an answer that another
  panel already holds (F6).

## Clarifications

### Session 2026-12-28

Autonomous run: each answer is the writer's careful default (lead decision, reversible), not the owner's; new words go to the owner.

- Q: When does an answer count as used? → A: When the song holds it: the candidate is stored in the song, or the applied change is
  stored in the song's folder. Only then is its file marked used. A song that is only in memory doesn't hold it yet.
- Q: How can a stop between the stored song and the used mark be told from a stop before the song was stored? → A: From the song
  itself: a kept candidate names its request, and an applied Create leaves the answer's chart as the song's newest chart (see
  Assumptions). At the next
  opening an unused file whose request the song names is marked used and not offered (never written twice); one the song doesn't
  name is offered again.
- Q: Which brought-back answers can be applied? → A: A whole answer of Create, Section edit or Global change, through exactly the
  checks of an answer that came now (the chart check, the locks, the preview, the person's Apply). An edit applies only to the song
  as it was when the request was made; if the song changed since, it is refused as today ("the song changed"), and the answer can
  still be shown, copied, saved or deleted.
- Q: What must the studio know for that? → A: Which verb asked, and for an edit the song's revision and the bars it was made for.
  The opening line of each request records them from now on, without any text. An answer of an older request without them can be
  shown, copied, saved or deleted, as today, and the panel says why it can't be applied.
- Q: Does "Discard the answer" mark the file? → A: Yes. Discarding is the person's choice about that answer, so it isn't offered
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
- Q: Is anything sent, booked or settled? → A: Never. Offering reads files; the only writes are the used marks of this feature,
  which rename a file in the answers folder, and the song's own storing when the person applies.

### Session 2026-12-28 (clarify)

Autonomous run: careful defaults (lead decision, reversible), not the owner's.

- Q: What happens when a brought-back Create answer is applied to a song that has notes by now? → A: Exactly what a fresh Create
  answer does with that song: the same preview and the same question before anything of the song is replaced; nothing is replaced
  without the person's Apply.
- Q: Does an unused stored answer stop being offered after some time or some number of openings? → A: No. It is offered until the
  person uses, discards or deletes it; the status line counts all of them, so old ones are never silent.
- Q: Which stored answers count as a new song's? → A: Those whose request's opening line says that no stored song was there (ruling
  450) and whose song was never stored in a folder. Once the New song window stores that song, they are that song's answers and are
  looked at when it opens.
- Q: Are the answers of songs without a workspace (the one shared record of MG-5231 FR-014) put into a panel now? → A: No. They stay
  as MG-5231 left them: counted in the status line with their folder, never put into a song or into the New song window.
- Q: Does "Discard the answer" ask before it lets a paid answer go? → A: No question, because nothing is lost: the file stays in the
  answers folder (marked used) and the panel says where it is. "Delete" keeps MG-5231's question.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A brought-back answer can be applied (Priority: P1)

The studio stopped after a paid Create or edit answer arrived. When the person opens the song again, the answer is back, and the
person can apply it exactly as if it had just come, without paying again.

**Why this priority**: today the paid work comes back but can't be used; the person can only copy it.

**Independent Test**: send with the scripted stand-in, stop the program after the answer arrived, open the song, apply.

**Acceptance Scenarios**:

1. **Given** a whole Create answer brought back at opening, **When** the person applies it, **Then** it goes through the chart check
   and the preview of a fresh answer, the song is made, and nothing is sent.
2. **Given** a whole Section edit answer brought back and the song unchanged since the request, **When** the person applies it,
   **Then** the edit is applied to the same bars, under the same locks.
3. **Given** the same and a song that changed since, **When** the person applies it, **Then** it is refused with the reason, nothing
   is written, and the answer can still be shown, copied, saved or deleted.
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

---

### User Story 3 - A new song's answer is not lost (Priority: P1)

**Why this priority**: Create in the New song with AI window is the first paid action most people use; after a stop its answer is
named by nobody.

**Independent Test**: Create in the New song window, stop before the song is stored, start the studio and make the window again.

**Acceptance Scenarios**:

1. **Given** a stored answer of a new song that was never stored, **When** the New song with AI window is made, **Then** its panel
   offers the answer, the status line says how many such answers there are and in which folder, and nothing is sent.
2. **Given** that answer applied and the new song stored in its folder, **When** the studio starts again, **Then** it is not offered.
3. **Given** a song's own panel, **When** the studio opens that song, **Then** no answer of a new song appears there, and no answer
   of that song appears in the New song window.

---

### User Story 4 - What the person discarded stays discarded, and nothing hides an unused answer (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an answer the person discarded, **When** the song opens again, **Then** it is not offered; its file is still there.
2. **Given** an older unused Create answer and a newer answer to a question, **When** the song opens, **Then** the Create answer is
   offered.
3. **Given** a whole answer that arrived after Cancel, **When** the song opens, **Then** it is offered as whole and can be applied.
4. **Given** an answer held by one panel, **When** another panel of the same studio is made, **Then** that panel doesn't offer it.

### Edge Cases

- The song's record that names requests can't be read: the answer is offered, never marked (offering twice is safer than losing it);
  applying it again is refused when the song shows the same change (FR-005).
- The file can't be marked after the song was stored: the next opening marks it (US2).
- The file vanished, or can't be read: named as MG-5231 does; nothing is offered.
- Several unused answers: the newest applicable one is offered; the status line counts all of them.
- The person opens a read-only window: offered and shown; Apply is off and says why.
- A new song's answer whose song later got a folder: it belongs to that song from then on and is offered when that song opens.
- Two studio windows open the same song: one stored answer is applied once at most (MG-5231's take-for-use stays).
- The answer is applied while its file is gone: the song still stores it; the mark fails harmlessly.
- A new song's answer applied in the New song window, and the window closed (or stopped) without storing the song: the answer is
  given back and offered by the next New song window (FR-009).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A stored answer MUST be marked used only after the song holds it: its candidate is stored in the song, or the applied
  change is stored in the song's folder. A song that is only in memory doesn't hold it.
- **FR-002**: At every opening of a song, a stored answer that was taken for use but not marked used, and that the song holds (a kept
  candidate names its request, or the song's newest kept chart text is, byte for byte, the chart taken from the answer), MUST be
  marked used and not offered. One the song doesn't name MUST be offered again, with no limit of time or openings, until the
  person uses, discards or deletes it.
- **FR-003**: A brought-back whole answer of Create, Section edit or Global change MUST be applicable through the same chart check,
  locks, preview, question before replacing the song (Create) and Apply as an answer that came now. An edit MUST apply only to the song revision and bars it was made for; if the
  song changed since, it is refused as today, nothing is written, and the answer stays.
- **FR-004**: The opening line of each request MUST record which verb asked and, for an edit, the song revision and the bars it was
  made for, and no text. An answer whose request lacks them MUST be offered for showing, copying, saving and deleting only, and the
  panel MUST say why it can't be applied.
- **FR-005**: Applying a stored answer MUST never write the same change twice: when the song already holds it (FR-002's test, a
  candidate of another keep or a Create whose chart is already the song's newest), applying or keeping it again is refused with the
  reason.
- **FR-006**: "Discard the answer" MUST mark the file used without asking and say where the file stays; "Delete" deletes it after
  MG-5231's question (unchanged). Neither is offered again.
- **FR-007**: Answers to questions and answers in which Claude declined stay marked used once shown (ruling 487); refused and
  cut-off texts stay shown once and then marked (MG-5231). None of them MUST be offered while an applicable unused answer of the same
  song waits, and none MUST hide an older unused answer.
- **FR-008**: A whole answer that arrived although Cancel was pressed MUST be stored and treated as whole.
- **FR-009**: When the New song with AI window is made, its panel MUST offer the newest unused stored answer of a new song (one whose
  request's opening line says no stored song was there and whose song was never stored in a folder), and the status line MUST say
  how many there are and in which folder. A new song's answer that was taken (applied in an earlier New song window) and whose song
  was never stored is given back first and offered. Answers of songs without a workspace (MG-5231 FR-014) stay counted only. A new song's answer MUST never be offered in a
  song's panel, and a song's answer never in the New song window.
- **FR-010**: One stored answer MUST be held by at most one panel of a studio at a time, also by a panel made later.
- **FR-011**: A read-only window MUST offer and show, and MUST NOT apply or mark. A taken answer is shown there as taken by
  another window or left by a stop, never applied, and its file keeps its name.
- **FR-012**: Nothing in this feature may send, resend, book, settle or close a request. The call record MUST hold no text of a
  request or an answer and no path (MG-4803 FR-008).
- **FR-013**: Tests MUST use the scripted stand-in only, make no outbound connection, and stop the program for real at the planted
  points.

### Key Entities

- **Stored answer**: a file in the song's answers folder, named after its request; unused, taken (by a window about to keep or
  apply it, or left so by a stop), or marked used.
- **Request facts**: on the opening line, the verb and for an edit the song revision and bars; no text.
- **Song's record of an answer**: the line in the song's own record that names the request a kept candidate or an applied change came
  from.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100 % of the tested stops between an answer's arrival and the stored song (Create, Section edit, Global change,
  New song window), the next opening offers the answer, with 0 requests sent.
- **SC-002**: In 100 % of the tested stops after the stored song and before the mark, the change is in the song exactly once and the
  answer is not offered.
- **SC-003**: 100 % of brought-back whole answers whose song is unchanged can be applied in the same number of presses as a fresh one.
- **SC-004**: 0 discarded answers are offered again; 0 newer question, declined, refused or cut-off answers hide an older unused one.
- **SC-005**: 0 bytes of request or answer text and 0 paths in the call record in every test.

## Assumptions

- MG-5231's answers folder, its used mark by renaming and its take-for-use between windows stay; this feature only moves the mark
  after the stored song and adds the checks above.
- A kept candidate already names the request it came from in the song's own record (`call_record`, read at the gate-13 join,
  ai_verb_panel.cpp). An applied Create doesn't name it; the song then holds the answer's chart as its newest kept chart text, and
  that is what tells it (plan, research R2). No song data format changes.
- Words shown to the person are defaults for the owner, listed in the contract; they change no behaviour.
- The Claude Code route keeps its own files (MG-4610) and is outside, as are the AI actions that keep answers in the song's task
  record.
- MG-4803's notice names only answers whose file could not be written; this feature handles answers whose file is there.
