# Feature Specification: Closing answers within a few seconds while another program holds the song

**Feature Branch**: `feat/mg-5402-close-held-song`

**Created**: 2026-12-31

**Status**: Draft

**Input**: MG-5402. When another program holds the song, every write at closing waits up to 5 s for itself, one after the other, on the window's own thread. Nothing is shown meanwhile. By reading: 10 to 15 s before the first question, up to about 30 s in one close.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The first question comes soon (Priority: P1)

A person closes the studio. Another program (a backup, a second tool) holds the song, and an AI answer or an edit is not saved yet. The person sees the question what to do after at most about 6 s of waiting, not after 10 to 20 s of a window that stands still.

**Why this priority**: a window that stands still for 20 s looks crashed. A person who then ends the program loses the answer that the question protects.

**Independent Test**: hold the song, let an AI answer and an edit wait, close the window, and add up the time that the writes were allowed to wait before the question.

**Acceptance Scenarios**:

1. **Given** the song is held and an AI answer and an edit wait, **When** the person closes the window, **Then** the writes before the first question wait 6 s together at most.
2. **Given** that question, **When** the person presses "Discard the answer" and the song is still held, **Then** the writes before "Changes not saved" wait 6 s together at most.
3. **Given** the song is held and has three open AI sessions, **When** the person closes the window, **Then** the writes before "Changes not saved" wait 6 s together at most.

---

### User Story 2 - Nothing is lost that is saved today (Priority: P1)

The waiting is shared, but every write is still tried, in the same order. If the song becomes free in the middle, the rest is saved.

**Why this priority**: a shorter close must never cost work.

**Independent Test**: hold the song for less than the waiting time, or let it go between two writes of the same close, and compare what is stored with a close without a hold.

**Acceptance Scenarios**:

1. **Given** the song is held for 2 s, **When** the person closes the window, **Then** everything is saved and the window closes without a question.
2. **Given** the first write of a close used up the waiting time, **When** the song becomes free before the next write, **Then** that write and all later ones are stored.
3. **Given** the song stays held, **When** a question comes, **Then** it lists exactly what is not stored, with today's words.

---

### User Story 3 - The question itself answers (Priority: P2)

While a question of the close is open, automatic saves try only briefly, so the buttons react.

**Why this priority**: the wait is only half solved when the question stands still too.

**Independent Test**: leave the question open while the song is held until an automatic save is due, and look at how long that save was allowed to wait.

**Acceptance Scenarios**:

1. **Given** a question of the close is open and the song is held, **When** an automatic save is due, **Then** it waits 0.25 s at most, comes later, and no failed save is shown beside the question. This holds for a save in the background too, as the studio does it by default.
2. **Given** the person pressed "Go back", **When** the next automatic save is due, **Then** it has its usual 5 s again, and an answer that waited is stored once the song is free.
3. **Given** "Changes not saved" and the song free again, **When** the person presses "Retry save", **Then** the save has its own 5 s, and the window closes.
4. **Given** the song is held and an edit waits for its save, **When** the program is ended while the close waits for the song or while a question of the close is open, **Then** the edit is offered when the song is opened again.
5. **Given** an edit's save was put off, **When** the person stays in the song and the song is free, **Then** the save starts at once: in the window's next turn (SC-007), without waiting for the next look at the song or the next checkpoint.
6. **Given** "Changes not saved" and an edit that waits, **When** the person presses "Close anyway (discard)", **Then** the edit is in no file afterwards, and the next start does not offer it.

---

### Edge Cases

- The song is held for longer than 5 s but not for good. Today a later write of the same close may still catch the moment, because it waits another 5 s. Now the question can come instead, and "Retry save" stores everything. Nothing is lost; the person is asked once more often.
- Another short write takes the song when the 5 s are nearly or fully used up. The later write of the close still has 0.25 s, so a short write does not lead to "Changes not saved" (FR-002). Four later writes always have their whole 0.25 s; a fifth one can have less, or be tried without waiting.
- A save was already on its way when the person closed. The close waits for it as today; that time counts as part of the 5 s.
- The save on its way began before the first question of the close and fails while that question is open. It has had its full 5 s, and the failure is shown as today.
- Another program takes the song in the moment between the short look and the save. That save waits its 5 s and can fail, as today.
- An answer of a paid request arrives while a question is open. It keeps the full 5 s, because it is stored only here and now, and a failed store ends the run. Apart from the two cases above, this is the only wait of more than 0.25 s while a question is open.
- An AI session is open but has nothing to record. It is not written, so it can't keep the close record from being written.
- The song is not held: the close writes the same things in the same order as today.
- A song without a folder, or a folder open for reading only: unchanged.
- Windows ends the session: unchanged. Nobody is asked and nothing new is skipped.
- Work that is slow for another reason than a held song does not use up the waiting time.
- Not in the 6 s: the work itself, the last try to store record lines of AI requests when the window does close (its own wait, as today), and the end of the Windows session, where each write keeps its own 5 s as today.

### Limits

Nothing that is stored can be lost or half written when the program is ended during a wait. An edit or answer that is still on its way can be lost by a forced end in these four cases, all of them there before this feature too:

1. The program is ended during the first short look at the song (0.25 s at most), before the edit is in the file of the kept edits.
2. The song is free at that look, and another program takes it right after it. The first write then waits up to 5 s while the edit is in no file.
3. An AI answer that only this window holds is not an edit. It is not in the file of the kept edits, and FR-010 does not cover it.
4. The file of the kept edits can't be written (no room, no right to write). Nobody is told, and the edit waits in the window alone.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: All writes to the song that a close makes before a question, or before the window closes, MUST share one waiting time of 5 s, with the short waits of FR-002 after it. Only time spent waiting for the song counts, not other work.
- **FR-002**: When the shared waiting time is used up, each later write of the same close MUST still be tried, and it MUST be allowed to wait up to 0.25 s, or what is left of the 5 s if that is more. These short waits MUST add up to 1 s at most; from then on each write is tried once, without waiting. So the waits that the writes of a close are allowed add up to 6 s at most, whatever their number. A wait can end a little later than allowed (the system wakes the program late). That overrun MUST NOT be taken from later writes, so the real time can be longer than 6 s by the overruns: full short waits and an exact 6 s can't both be promised.
- **FR-003**: No write MAY be left out, moved or split because of the shared waiting time. The order of a close stays: answers of AI action windows, the session's answers and rejections, the view, the save on its way, the waiting edits, the open sessions, the close record.
- **FR-004**: The shared waiting time MUST start fresh with each close, after each question of the close, and with each "Retry save". Saves outside a close MUST have their usual waiting time.
- **FR-005**: While a question of the close is open, every automatic save that becomes due (the session draft, the view, the waiting edits, on the window's thread or in the background) MUST wait 0.25 s at most while another program holds the song, apart from the edge cases above. No such save is handed to the background then. It has not failed: it MUST come later by itself, and no failed save is shown. As soon as the person stays in the song, a save of edits that was put off MUST start at once (SC-007), with its usual waiting time.
- **FR-006**: An answer of a request that arrives while a question is open MUST keep the usual waiting time.
- **FR-007**: An open AI session without a running or queued step that a close has to mark MUST NOT be written at closing. One that has such a step MUST be marked as interrupted, as today.
- **FR-008**: The questions, their buttons, their words and what they list MUST stay as they are. No new text is shown.
- **FR-009**: The close MUST send nothing to a provider and MUST write nothing to a log or file that it does not write today, except for FR-010.
- **FR-010**: Edits that wait for their save while a question of the close is open MUST lie in the file of the kept edits (MG-4370) from the moment the question opens, or from the moment their save is put off. When another program holds the song at the start of the close, edits that wait then MUST lie there before the close waits for its first write. The short look at the song for this (0.25 s at most) counts as waiting (FR-001). The file MUST go when the edits are stored or the person gives them up. When the program is ended meanwhile, the edits are offered at the next opening, with MG-4370's words. After a normal close no such file is left, and the next start offers nothing to recover.

### Key Entities

- **Shared waiting time**: how long the writes of one close may still wait together for a song that another program holds. Lives in memory only, for one close.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the song held, the waits that the writes were allowed before each question add up to 6 s at most, with an unsaved answer, a waiting edit and three open sessions (today 10 to 30 s).
- **SC-002**: With a hold of 2 s, 100 % of what waits is saved by the same close, without a question.
- **SC-003**: When the song becomes free between two writes of one close, every later write is stored. A short write of another program (up to 0.25 s) after a hold of nearly 5 s makes no later write fail.
- **SC-004**: While a question is open, no automatic save that becomes due waits longer than 0.25 s, and none is handed to the background while the song is held, apart from the edge cases.
- **SC-006**: While a question is open, 100 % of the edits that wait for a due save are in the file of the kept edits. With the song held, the edits that wait at the start of a close are there before its first write waits; after they are stored, no such file is left.
- **SC-007**: A save that was put off starts within 20 turns of the window's event loop after the question is answered, and within 5 s on a loaded machine. That is half the time between two checkpoints (10 s), and the turns tell it from the look at the song that comes every second.
- **SC-005**: The texts of the questions are the same, character for character, as before.

## Assumptions

- 5 s is today's waiting time of one write; it stays the measure, so that a short hold behaves as today.
- 0.25 s is the short try that the studio already uses before a start (MG-2900).
- The automatic save of the view asks for the song in the same way as the draft and a waiting edit. It has no test case of its own; the draft and the edit have one, the edit both in the background and on the window's thread.
- "Up to 7 s" in the ledger's AC-1 and AC-2 is the shared 5 s, the short waits (1 s at most), their overruns and the work itself. The tests count the allowed waits; a wall-clock limit is only an addition.
- On a machine where the engine's pauses last longer than asked for, the real wait can be longer than the counted one.
- Follows MG-4399 and MG-2900, which say what is asked and tried again; they stay unchanged.
- Out of scope: opening a held song (MG-4859), the consent store (MG-5285), a notice while the window waits.

## Clarifications

### Session 2026-12-31

Decided without a question (reversible defaults; the lead's five points of 2026-12-31 are the basis):

- Q: May a write be left out once the song has answered "busy"? → A: No. It has a short wait of 0.25 s, and all short waits together 1 s; after that it is tried once without waiting (FR-002). Without the short wait, any other short write right after a hold of nearly 5 s would lead to "Changes not saved"; without the 1 s, many open sessions would make the close long again.
- Q: Does the waiting time go on after a question? → A: No. It starts fresh with every question and every Retry save (FR-004).
- Q: What happens to an answer that arrives while a question is open? → A: It keeps the full 5 s, as today; losing a paid answer is worse than a question that stands still once (FR-006).
- Q: Does the time of a save that was already on its way count? → A: Yes, as far as the close waited for it (FR-001).
- Q: Is a save in the background put off too? → A: Yes (lead, 2026-12-31): otherwise "save failed" could still show beside the question (FR-005).
- Q: Where are edits whose save is put off, if the program is ended? → A: In the file of the kept edits. MG-4370 writes it only after a failed save, so the close writes it itself (FR-010).
- Q: Are the edits kept while the close waits, before any question? → A: Yes. That is when the window stands still and a person may end the program (FR-010).
- Q: Is a session without anything to record still written, so that its write can fail? → A: No. It is only read (FR-007).
