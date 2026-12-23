# Feature Specification: An AI's new song with only remarks is kept, and a paid answer is never lost (MG-4260)

**Feature Branch**: `feat/mg-4260-ai-new-song-with-warnings`

**Created**: 2026-12-23

**Status**: Draft

**Input**: found while building MG-4253: the AI panel refuses an AI's new song for every remark on a line, although `midi-export` accepts the
same text. The panel then shows only the remarks. On the Claude API route the paid answer is stored nowhere, so it is gone when the person
closes the window. The lead ruled on the storage of answers on 2026-12-22.

**Id**: MG-4260 is reserved. It enters the ledger after the running gate; `mg_ledger bind` for this folder comes then.

## Clarifications

### Session 2026-12-23

Answered by the author from the lead's rulings and the present code; each can be changed later.

- Q: Two places can hold transcripts. Which one is used? → A: The song's own encrypted store (Tools > Transcripts). The other one, in the AI settings, isn't encrypted and stays as it is.
- Q: Does the program ask when an edit was already kept as a candidate in the song? → A: Not on closing, because the candidate stays in the song. Cancel and the next Prepare discard the candidate, so they ask.
- Q: What happens with a part of an answer, when the call failed on the way? → A: It is a refused answer: shown with the reason, and it can be saved. It is never applied.
- Q: Does the program ask while a request is still running? → A: Yes, if it is a paid one (lead, 2026-12-23): stop it and close, or keep the window open. Stopping may still cost money.
- Q: Does an answer to a question ("Ask") count? → A: Yes (lead, 2026-12-23). Every paid answer counts, with music or without.
- Q: What may the person do in the panel while a request runs? → A: Stop it, or close with the question. The list of kinds is off, and Create on the first page says why it waits (lead, after the second reading).
- Q: What happens with a running paid request when the cap, a price, the model or the connection is changed? → A: It finishes under the settings it was sent with, and the window says so; the new ones count from the next request. Offline, Local only and a withdrawn consent stop it at once (lead).
- Q: Is the part of an answer shown that came before its stream broke? → A: Yes, like a cut answer (lead).
- Q: Is any other place accepted that keeps words of an answer with transcripts off? → A: One, outside this panel: the plan of a refused song plan as a local draft (MG-624) (lead).
- Q: The brief part puts the AI's song on a draft line of the open song before the person decides. Is that allowed? → A: Yes, if it is said (lead's second option, 2026-12-23). The check, the repair and the record of the sends all work on that line, so writing it only on the person's word would be a large change.
- Q: Is a remark shown that belongs to the whole song and has no line? → A: Yes, without a line number, as `midi-export` prints it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new song with only remarks can be used (Priority: P1)

A person asks the AI for a new song. In the answer one drum row stops in the middle of a bar. The song has no error, so the person can use
it. Before Apply the panel names the row and says how many steps were taken as rests, so that nobody applies a cut song without knowing.

**Why this priority**: today a whole paid song is refused for a few missing dots.

**Independent Test**: give the AI panel a stand-in answer with a 20-step drum row in 4/4, read the preview, press Apply, and compare the
notes of the song with those of `midi-export` for the same text.

**Acceptance Scenarios**:

1. **Given** a new song whose only remark is a 20-step drum row in 4/4, **When** the answer arrives, **Then** Apply is on, and the preview
   names the line, the 20 steps, the 16 steps of a bar and the 12 rests that were added.
2. **Given** that preview, **When** the person presses Apply, **Then** the song has the same notes as the file that `midi-export` writes for
   the same text.
3. **Given** a new song without any remark, **When** the answer arrives, **Then** the preview has the same text as before this feature.
4. **Given** a new song that stops before its end line, **When** the answer arrives, **Then** it is refused, Apply is off, and the reason
   says that the song is cut off. It is not called a "decline".

---

### User Story 2 - A refused answer can be read and saved (Priority: P1)

The AI's song has an error, or its edit breaks a rule. It stays refused. The person paid for it, so the panel shows the whole answer beside
the reasons and can save it as a file.

**Why this priority**: today the person sees the reasons only and can't get at the text.

**Independent Test**: give the panel a stand-in song with an error, compare the shown answer with the text that came in, save it, and
compare the file.

**Acceptance Scenarios**:

1. **Given** a song with an error, **When** the answer arrives, **Then** Apply is off, the reasons are listed, and the whole answer is shown
   as it came.
2. **Given** that answer, **When** the person presses "Save the answer as a file" and chooses a place, **Then** the file holds the answer
   byte for byte, and the panel names the file.
3. **Given** an edit that is refused because it changes notes outside the selection, **When** the answer arrives, **Then** the reason and
   the whole answer are shown in the same way.
4. **Given** a valid answer whose Apply is refused, for example because the song changed in the meantime, **When** the panel says so,
   **Then** the whole answer is still shown and can be saved.
5. **Given** any of these cases, **When** time passes or the person saves the answer, **Then** no further request is sent.
6. **Given** a file that can't be written, **When** the person saves, **Then** the panel says why, the answer is still shown, and it still
   counts as unsaved.

---

### User Story 3 - A paid answer isn't thrown away by accident (Priority: P1)

An answer of the Claude API isn't stored by itself. The panel says so. If the person cancels, closes the window or prepares another request
while a paid answer is neither applied nor saved, the panel asks first. An answer of Claude Code is stored on this computer, as before, and
the panel names the file.

**Why this priority**: closing the window is the usual way to lose the answer.

**Independent Test**: with a stand-in for the API route, receive a refused song and close the window: a question comes. With a stand-in for
the Claude Code route, receive the same song: the panel names the file.

**Acceptance Scenarios**:

1. **Given** an unsaved paid answer that wasn't applied, **When** the person presses Cancel, closes the new-song window, sends another
   request, prepares one while a song or an edit could still be applied, or closes the studio, **Then** the program asks: save the answer, discard it, or go back. "Go back" is the
   default.
   This also holds for an answer to a question and for a refusal by the AI ("declined"), and for every answer of the brief part.
2. **Given** that question, **When** the person goes back, **Then** nothing is closed and the answer is still shown.
3. **Given** that question, **When** the person chooses to save and the file is written, **Then** the action goes on; **When** the person
   doesn't choose a file or it can't be written, **Then** nothing is closed.
4. **Given** an answer that was applied or saved, **When** the person closes the window, **Then** there is no question.
5. **Given** an answer over the Claude API with transcripts off, **When** it arrives, **Then** nothing of its text is stored, and the panel
   says that it is only in this window and is lost if the window closes, the program stops or the power fails.
6. **Given** an answer over the Claude API in a song with transcripts on, **When** it arrives, **Then** the request and the answer are kept
   in the song's encrypted store, and the panel says so. The question of scenario 1 still comes, because the studio can't show the text of
   an encrypted transcript.
7. **Given** an answer over Claude Code, **When** it arrives, **Then** the panel names the file that holds it, and closing needs no question.
8. **Given** a paid request that is still running, **When** the person closes the window or the studio, **Then** the program asks: stop the
   request and close, or keep the window open. Keeping it open is the default, and the request runs on. After "stop", the window closes by
   itself when the request has ended; an answer that arrived is asked about first.
9. **Given** the new-song window with an unsaved answer in its brief part, **When** the person applies a new song and it is stored, **Then**
   the window names the folder, stays open and still shows the other answer.
10. **Given** a song that the brief part wrote in the new-song window, **When** the person presses Apply there, **Then** the song gets its
    folder like any new song; **When** the person closes instead, **Then** the program asks.
11. **Given** an answer of Claude Code that was complete when the person stopped the request, **When** its file can't be written, **Then** the
    panel shows the answer and says that it arrived whole but could not be saved, and closing asks.
12. **Given** a song with transcripts on is open, **When** a request over the Claude API is prepared, **Then** the preview names that song and
    the encrypted copy before anything is sent.
13. **Given** a paid request that is running, **When** the person looks for another kind of request or presses Create on the first page,
    **Then** the list is off, Create says that the AI is still working, and the answer arrives in the window as if nobody had touched it.
14. **Given** a song of the brief part that could be applied, **When** its Apply is refused because the brief or the song changed, or the
    person starts another Write, **Then** its answer counts as unsaved, and the next Send and closing ask.
15. **Given** a paid request that is running over the Claude API, **When** the person changes the cap, a price, the model or the connection,
    **Then** it finishes, the window says that the new settings count from the next request, and the answer can be used; **When** the person
    chooses Offline or Local only or withdraws the consent, **Then** it stops at once.
16. **Given** an answer that comes piece by piece, **When** the connection breaks, **Then** the pieces that came are shown with the reason, and
    closing asks.

---

### User Story 4 - An edit with only remarks can be used (Priority: P2)

A person asks for a change of some bars or of the whole song. The answer brings a new remark, such as a short drum row, and no error. The
change can be applied, and the remark is shown first.

**Why this priority**: the same loss, but the song itself isn't touched.

**Independent Test**: give the panel a stand-in edit with a short drum row in the selected bars, and one that also touches a locked track.

**Acceptance Scenarios**:

1. **Given** an edit of the selected bars whose only new remark is a short drum row, **When** the answer arrives, **Then** Apply is on and
   the preview names the row and the rests.
2. **Given** a change of the whole song whose only new remarks aren't errors, **When** the answer arrives, **Then** the same holds.
3. **Given** a song that already has such a remark, **When** an edit doesn't add another, **Then** the preview doesn't name the old one as
   new.
4. **Given** an edit with a new error, a change outside the selection or a change of a locked note, **When** the answer arrives, **Then** it
   is refused with the same reason as before.

### Edge Cases

- The answer holds an error and a short row: it is refused; both the error and the row are listed, so the person sees all that was found.
- A question about the song ("Ask") and a plain refusal by the AI ("The AI declined") are shown in full as before. They can be saved. They
  cost money too, so the next Send, Cancel and closing ask while they aren't saved.
- An answer from a practice stand-in ("mock") costs nothing, so closing doesn't ask.
- The request was cancelled or failed and no text came back: nothing is shown, saved or asked. If a part of the text came back, it is
  treated as a refused answer. If the Claude Code route kept a file, the panel names it.
- Streaming is off (the default) and the answer breaks off, stalls, is cancelled, is too large or can't be read: the body as far as it
  came is shown as it came (the raw reply of the service), with the reason, marked as not complete, never applied, and asked about like a
  refused answer. A body over the size limit is shown as far as it was read; the message says that the rest wasn't read. Nothing of it
  is written to disk unless transcripts are on (then only in the encrypted copy).
- A paid request is still running when the window closes: the program asks (US3 8). It ends while the question is open: its answer is asked
  about like any other. A stand-in's request is cancelled without a question.
- The request was stopped for closing, and the answer arrives whole all the same: it isn't applied or repaired by itself; it is asked about.
- The studio is closed after a request over the Claude API was only prepared, or was sent and settled: it closes normally. (Before, the
  studio could crash here, because the consent record was removed before the panels that still used it. The fault is also on main.)
- The person changes the kind of request or the selection while a paid answer is shown, also one to a question: the answer stays readable
  until the next Send, which asks first. A stand-in's usable answer is emptied.
- The answer was refused and the person prepares another request: nothing is lost, so there is no question. The answer stays until Send.
- The answer belongs to the brief part of the panel (sentence, brief, song): if it can't be used and no file holds it, it is offered there
  in the same way, one box for each answer, and closing asks. An answer that became the brief in the editor counts too, until a song's
  record holds that brief.
- The brief part wrote a song in the open song: the song is on a draft line of that song, whether it can be applied or not, and also after
  Discard. The panel names the line and says that a portable archive holds it too. If the rest of the answer isn't in a file, closing asks
  only when the song can't be applied; the question names the draft line. In the new-song window there is no such line, because its song is
  only in memory: there every answer of the brief part is asked about until the song has a folder.
- A new song was stored, and another paid answer in the window isn't saved, or another paid request runs: the window stays open (US3 9).
- The file that Claude Code wrote was removed or changed since: the window holds the only copy again, so the question comes.
- Transcripts are on, but the encryption fails or this computer has none: nothing is stored, and the panel says that the answer is only in
  this window, with the reason.
- The answer file of Claude Code couldn't be written: the panel treats the answer like one of the API: only in this window, with a question.
  This also holds for an answer that was complete when the person stopped the request.
- The new-song window's own song isn't a song folder yet and has no transcript setting. If the studio has a song folder open with transcripts
  on, the call belongs to that song's record (MG-4207), and the encrypted copy is kept there. The preview says so before anything is sent
  and names that song (FR-021).
- The open song changed between the preview and Send (an edit, a lock): nothing is sent or booked, Send goes off and the window asks for a
  new preview (FR-034). After a refused Apply of an edit, Send stays off for the old song.
- Another song is opened, or transcripts are switched on or off, between the preview and Send: nothing is sent. The window says why, and the
  person reads the up-to-date line first. A request that is already running goes on and is kept in the song that was open when it was prepared.
- The program crashes or the power fails while an API answer is unsaved: the answer is lost, and no question can come. The panel and the
  guide say so beforehand.
- The answer holds an e-mail address, a file path or a key: the panel says so above the Save button and in the question. The answer isn't
  changed; a file that the person saves holds these parts too.
- The person applies a new song, but the song's folder can't be made: the answer counts as not applied again. It is shown, can be saved, and
  closing asks.
- The answer is very long (up to the largest answer the request allows): it is shown and saved whole.
- The person changes the cap and then chooses Offline while the same request runs: it stops, although its connection was already replaced.
- The host of the running request is taken off the list of approved hosts: it stops, as with Local only.
- An answer that comes piece by piece breaks before its first word: nothing is shown, saved or asked.
- The AI's own service refuses to answer in the middle of an answer: only the reason is shown (a known small gap; no word of it is kept).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A new song from the AI MUST be refused only for an error, for a missing end of the song, or because it can't be built. Other
  remarks MUST NOT refuse it.
- **FR-002**: The preview MUST list every remark of the answer that isn't an error before the person can apply it, one line each, with the
  chart line (if it has one) and the same text that `midi-export` prints. For a filled drum row this text MUST give the steps found, the
  steps of a bar and the rests added.
- **FR-003**: An applied new song MUST have the same notes as the file of `midi-export` for the same text.
- **FR-004**: An answer that has a song's first line but no end line MUST be refused as cut off, with that reason, and MUST NOT be reported
  as a decline.
- **FR-005**: An edit of selected bars or of the whole song MUST be refused for new errors, not for new remarks. New remarks MUST be shown
  as in FR-002. A remark that the song had before MUST NOT be shown as new.
- **FR-006**: The checks of locks, selection, permitted fields and echoed bars MUST give the same refusals as before.
- **FR-007**: Whenever an answer with a song or an edit isn't applied, for whatever reason, and also when only a part of it came back, the
  panel MUST show the whole answer as it came, beside the reasons. The one gap is named in the edge cases: the AI's service refuses.
  Over the Claude API with streaming off (the default) the same holds for an answer that breaks off, stalls, is cancelled, is larger
  than the size limit or can't be read: it is handed over as far as it came and shown, marked as not complete (lead, 2026-12-23). Shown
  isn't stored: nothing goes to disk unless transcripts are on. The size limit on what is read stays, and the message says that the rest
  wasn't read.
- **FR-008**: The panel MUST offer "Save the answer as a file" for every received answer. The file MUST hold the answer byte for byte. A
  failed save MUST be named and MUST leave the answer shown and unsaved. An existing file MUST NOT be replaced without the person's consent.
  Before a file is written the panel MUST say whether e-mail addresses, file paths or keys were found in the answer, and that the file will
  hold them.
- **FR-009**: Before a paid answer of any kind is dropped, the program MUST ask, unless the answer was applied to a stored song, was saved, or
  is stored in a readable file, or its edit stays in the stored song as a kept candidate, or the brief part's song that can be applied stays
  there on a draft line. An answer of the brief part that became a brief is safe when a stored song's record holds that brief. This covers
  Cancel, the next Send, a Prepare that drops a result that could be applied, Discard in the brief part, closing the new-song window by any
  means and its closing by itself after a stored song, and closing the studio. Another kind of request, another selection and a Prepare after
  a refusal don't drop a paid answer. The choices MUST be save, discard and go back; "go back" MUST be the default and the meaning of Escape.
- **FR-010**: The text of an answer over the Claude API MUST NOT be stored by itself. The panel MUST say that the answer is only in this
  window and is lost if the window closes, the program stops or the power fails. The one exception is the song (not the rest of the answer)
  that the brief part puts on a draft line of the open song: FR-027. A usable edit is no exception to the text rule, but its result, the
  AI's rows as notes, is kept in the open song as a candidate before the person decides (as before this feature); the panel shows it, and
  Cancel discards it. Outside this panel the lead accepts one more exception: when a song plan is refused, its text stays in the song as a
  local draft, also with transcripts off (MG-624). The privacy guide names it.
- **FR-011**: If transcripts are on for the song, the request and the answer over the Claude API MUST be kept in the song's encrypted store,
  under its present rules: known secrets removed first, encrypted before writing, with an expiry date, deleted with the present controls,
  and left out of the portable archive. The panel MUST say whether this copy was kept.
  If it wasn't, the studio MUST name the reason: a failed write in the status bar, a computer that can't encrypt in Tools > Transcripts.
- **FR-012**: The Claude Code route MUST store its answers as before, and the panel MUST name the file. An answer that arrived whole before
  the person stopped the request, and whose file can't be written, MUST be shown with that reason, in both parts of the panel.
- **FR-013**: None of this may send a request. Each call MUST still have exactly one recorded outcome, with the codes
  used before; a cut-off song now counts as refused (FR-004), no longer as declined.
- **FR-014**: The request text, the consent, the cost limits and the preview of an answer without remarks MUST stay as they are.
- **FR-015**: Every new control and text MUST be reachable by keyboard and have a name for screen readers. The guide for people MUST describe
  what happens to an answer on each route, on two pages: docs/guides/ai-composer.md ("The answer in the AI panel") and
  docs/guides/privacy-security.md ("What is kept").

### Key Entities

- **Answer**: the text of one reply, exactly as it came, with the place where it is stored (none, a file of the route, a file the person
  saved) and whether it was applied.
- **Remark**: a finding of the chart reader that isn't an error, with its line and text.

### One rule with MG-3939

MG-3939 keeps a paid reply that could not be used. Both features meet in the AI panel, and the stricter promise holds:

- **FR-016**: There MUST be one place for an answer (the answer box), one saving action ("Save the answer as a file") and one question before
  an answer is lost. An answer that was not used can also be hidden, shown, copied and, after a question, deleted with its file (MG-3939).
- **FR-017**: An answer that was not used MUST be asked about before the next Send and before closing, even if it is not a song or an edit,
  and, for a stand-in's answer, even though it cost nothing.
- **FR-018**: A file MUST count only while it exists and holds the whole answer; its content is compared, not only its name. The API route writes no such file; this replaces FR-001 and
  FR-006 of MG-3939 for that route. For Claude Code both stay as they are.
- **FR-019**: If the song's store can't be opened, an edit MUST NOT be offered for Apply, and its answer is treated as not used (MG-3939).

### One rule with MG-4048 and MG-4131

MG-4048 and MG-4131 record a reply that was cut off or refused with its code and the model that served it, never with its
words. This feature shows the person every paid answer. Both hold together: the window gets the words, the record doesn't.

- **FR-023**: a reply that is refused after it arrived, because it was cut at the output limit (`route.api.reply_cut_off`) or
  because the checks of the connection refused it (for example a hidden control character, `response.encoding`), MUST be shown
  in the answer box as it came. It is never applied. It can be saved, and it is asked about like any unused answer.
- **FR-024**: the record of that call MUST hold the code, the usage and the served model, and MUST NOT hold any of the words.
  This is the present record; nothing is added to it. The words are kept only as FR-011 allows (transcripts on, encrypted).
- **FR-025**: the refused words MUST reach the window apart from the text of a usable reply, so that no other part of the
  program reads them as an answer. They are shown as plain text.
- An answer to a question ("Ask") that was cut at the output limit is an answer that was not used, too: it is shown with the
  reason, not as if it were whole.

### Closing, the brief part and the new-song window

Decided by the lead on 2026-12-23, after an independent reader found five gaps.

- **FR-026**: While a paid request runs, closing the new-song window or the studio MUST ask whether to stop it or to keep the window open.
  The question MUST say that a stopped request may be charged. "Keep the window open" MUST be the default and the meaning of Escape, and
  MUST leave the request running. After "stop" the program MUST NOT send, repair or apply anything more, and the window MUST close by itself
  when the request has ended, after the question of FR-009 for what arrived.
- **FR-027**: When the brief part has put the AI's song on a draft line of the open song, the panel MUST say so, name the line and say that a
  portable archive of the song holds it too, for a song that can be applied, for one that can't, and after Discard. It MUST NOT say that
  nothing was kept. For a song that is only in memory it MUST NOT name a line.
- **FR-028**: Every Apply in the new-song window MUST store the song in a folder: a new song, a song of the brief part, the offline song, and
  an edit of a song that has no folder because an earlier try failed. If the folder can't be made, the answers count as unsaved again.
- **FR-029**: After a song was stored, the new-song window MUST close by itself only if no other paid answer in it is unsaved and no other
  paid request runs. Otherwise it MUST stay open, name the song's folder and say why it stays.

### While a request runs, and answers that lose their song

Decided by the lead on 2026-12-23, after the second independent reading.

- **FR-030**: While a request of the panel runs, nothing but its own end MUST take it away: the list of kinds MUST be off, and a Create on the
  first page MUST NOT touch it and MUST say that the AI is still working. Its answer MUST arrive in the window and be usable as before.
- **FR-031**: When a song of the brief part can't be applied any more (its Apply is refused, as out of date or for any other reason such as
  a lock or the disk, or another Write or a new brief of
  the AI takes its place, also one without an AI), its answer MUST count as unsaved again until the person has saved or discarded it, unless
  a file holds it. The next Send and closing MUST ask, and a refused Apply MUST say where the answer is. A Write or AI brief that the person
  stops at the question about personal details (Cancel or Edit) prepares nothing and MUST leave the earlier song's Apply in place: the
  question comes before a new run starts, and a Keep still covers its sentence only in the run it was given for (MG-3450).
- **FR-032**: A changed cap, price, model or connection MUST NOT stop a running paid request of the panel. It finishes under the settings it
  was sent with, and its connection sends nothing after it. While it runs, the window MUST say that the new settings count from the next
  request. Offline, Local only, a host that is no longer approved and a withdrawn consent MUST stop it at once, also when another change came
  first. Nothing is sent again. The window MUST name the setting that stopped it, in both parts of the panel (code `route.api.stopped_by_settings`, for Claude Code
  `route.cli.stopped_by_settings`: Offline, Local only,
  or the host taken off the list), never "Cancelled", which is the person's own Cancel. The brief part says it with `proof_e.send_stopped_by_settings`
  and the same words.
- **FR-034** (reader AA fault 3): After a refused Apply of an edit, Send MUST stay off until a new preview: one call has one outcome. Send
  MUST compare the song with the one the preview was made from, in the AI verbs (a Write of the brief part doesn't read the song); when it changed since, nothing is sent or booked, and the window asks for
  a new preview.
- **FR-033**: The part of an answer that came before its stream broke, ended early or was stopped, and without streaming the body as far as
  it came (FR-007), MUST be shown and kept like an answer that
  was cut (FR-023 to FR-025): with the reason, never applied, saved on request, asked about; its call's record gets no word of it. With
  transcripts on, the encrypted copy holds the part too.

### Who writes to the song's encrypted transcripts

The store is off by default. Checked in the code on 2026-12-23:

| Feature | Writes there? |
|---|---|
| MG-4131 (audit rows of the candidates) | No. Its FR-014 only says that raw answers aren't stored. |
| MG-3939 | No. |
| MG-4207 (merged into this branch) | Yes, the only writer, when transcripts are on: for each exchange of the composer session, of the AI song flow and of the Claude API route of this panel. |
| MG-4260 (this feature) | No. Its own writer went when MG-4207 was merged (lead's decision of 2026-12-23). |

**FR-020**: one exchange MUST give exactly one row in the song's record, and with transcripts on exactly one transcript (none on a computer
that can't encrypt). MG-4207's writer covers every chain, so it is the only one. The panel gets the number of the row with the answer,
looks for its transcript and says whether it is there. The row (names, counts and fingerprints, no text) is written
also when transcripts are off, as MG-4207 defines it.

### A copy in another song is announced before sending

The lead decided on 2026-12-23 that a stored copy nobody is told about isn't acceptable.

**FR-021**: if the AI panel sends over the Claude API while a song is open whose transcripts are on, the preview MUST say before sending
that an encrypted copy of the request and of the answer will be kept in that song, and MUST name it. This holds for the AI verbs of the open
song and for the new-song window, in both for the brief part too, and for the question before a repair request. The line MUST NOT appear when no song is open, when transcripts are off,
when the open song is read-only, when this computer can't encrypt, or for Claude Code, because then no such copy is kept. If what the line
says has changed since the preview, Send MUST send nothing and show the new line. After the answer, the panel MUST name the song that holds
the copy.

**FR-022**: a call MUST be kept in the record of the song that is open when it is prepared. A connection made for another song, or for no
song, MUST NOT send again; a request that is running on it MUST go on, because its answer is paid. Before this change a
connection made while no song was open stayed in use after a song was opened, so its calls were in no song's record.

**For later, not built now**: the open song is arguably the wrong place, because the request belongs to a song that doesn't exist yet. The
better way: the new-song window keeps the call's row and, if the person wants transcripts, the encrypted text in memory. When the new song
gets its folder, both go into the new song. If the person discards the answer, the text goes with it, and the row stays in the studio's own
list of calls. This needs a decision on two points: which setting counts for a song that has none yet (proposal: ask once in the window,
default no), and whether costs of a discarded new song may be missing from every song's record (the budget journal still holds them).

### Tests of MG-3939 and MG-4046 that changed

Approved by the lead on 2026-12-23. One rule stands behind all of them: on the API route nothing is stored by itself, everything is shown,
and nothing is lost without a question. MG-4131 FR-014 (reply text is stored only with transcripts on) is the stricter promise, so it holds.
The amendments `001.md` of MG-3939 and MG-4046 say the same. "Only here" stands for the sentence of FR-010.

| Test | Before | Now |
|---|---|---|
| `refusedReply`, 3 API rows | the message names a file with the reply; closing asks nothing | no file holds the reply; the message ends with "only here"; closing asks, and "no" keeps the window |
| `refusedReply`, all rows | the text is hidden until Show | the text is shown at once (FR-007); the button hides and shows it |
| `failedCallWithText` | the part that arrived is in a file | it is shown, "only here", and in no file |
| `unreadableReply` | the message names the file | "only here", and in no file |
| `privatePartsAreOnlyInTheWindow` | a file without the personal data is written; the message says so | nothing is written; the panel says that e-mail addresses, file paths or keys are in the answer before the person saves; the saved file equals the answer; an answer without such data says that none were found |
| `unsavedReplyIsAskedAboutBeforeTheNextSend` | only when the folder can't be written | always on the API route; the question has the words of the contract |
| `savedReplyAsksNothing` | API | Claude Code with the same checks, and an API row: after the person's Save the next Send asks nothing, and when that file is gone, closing asks |
| `newSongThatCannotBeStored` | "The reply could not be saved: ..." | "only here" |
| `deleteTheReply` | API, with its file | Claude Code with the same checks, and an API row: the question says that the reply is lost; the record of the call stays |
| `archiveHoldsNoReply` | API: the file lies outside the song | API: no file at all; Claude Code: the file lies outside the song; the archive and the song hold neither |
| `briefReplyIsNamed`, 2 API rows | file named, folder button | no file, no button; the reply is offered in the brief part |
| `unsavedBriefReply` | "The reply could not be saved." | "only here" |
| `replyFileCase`, now `replyIsNotStoredCase` (`api_verb_route_check.cpp`) | each reply is in `replies/`, personal data removed | the whole text is in the answer; no file of the route holds a part of it; no `replies` folder |
| `everyReplyOfASendIsListed`, `savedReplyThatIsGone` (`test_proof_e_gui.cpp`) | "The reply could not be saved." when the text came but no file holds it | "only here" |
| `longPathWraps` (`test_proof_e_gui.cpp`) | compares the two widths | the same comparison; the answer box, which exists only without a file, is hidden before both widths are measured |

One test of MG-4048 and MG-4131 changed with FR-023 and FR-024 (lead, 2026-12-23). It runs with the real connection and a stand-in
for the AI.

| Test | Before | Now |
|---|---|---|
| `test_mg4048_verb_reply_refused`, both rows (`cutOffReplyNotUsed`, `chainRefusedReplyKept`) | the panel says "not resent"; nothing is said about the text | the panel says "nothing is resent" and ends with "only here"; the box shows the whole reply, also the refused one with the hidden character |
| the same, record | the route's records hold none of the words | no call record and no budget journal under the studio's test folder holds them; the code, usage and served model are recorded as before |

With FR-009, FR-018 and FR-027 (lead, 2026-12-23) four more expectations changed:

| Test | Before | Now |
|---|---|---|
| `droppingAsksBeforePaidAnswerIsLost`, a paid decline | closing asks nothing | closing asks |
| `routeFileIsNamed` | any file with the name counts | the file holds the answer |
| `everyReplyOfASendIsListed` | "Nothing was kept (CODE)" | "The song cannot be applied (CODE)", with the draft line and the archive |
| `briefReplyIsNamed`, Claude Code row | no answer box | the box is there and hidden; it shows itself when the file is gone and the person goes back |

Unchanged: `mainWindowAsksBeforeClosing`, `stoppedCodeSendKeepsThePlace`, and every Claude Code row except for the text being shown at once.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Of made-up new songs with a 20-step and with a 36-step row in 4/4 and no error, all can be applied (before: none), each with
  the row named before Apply and with the notes of `midi-export`.
- **SC-002**: For each kind of refusal (error, cut-off song, broken rule, refused Apply) the shown answer has the received text without a
  missing or changed word, the saved file equals it byte for byte, and the number of requests sent stays 1.
- **SC-003**: In every way of leaving listed in FR-009 an unsaved paid answer is dropped only after the person chose "discard".
- **SC-004**: With transcripts off, no file and no record of the API route holds any line of the answer. The song itself holds only what is
  named in FR-010: the kept candidate of a usable edit and the brief part's draft line.
- **SC-005**: Answers without remarks give the same preview, the same song and the same recorded outcome as before.
- **SC-006**: In the new-song window and in the AI verbs of the open song, the line of FR-021 is there in every case in which a copy is then found in the open song, and in no other.
- **SC-007**: For a reply cut at the output limit and for one refused by the connection's checks, the box holds every received
  character, one request was sent, and no file of the program holds a word of it while transcripts are off.

- **SC-008**: In each way of closing while a paid request runs, "keep the window open" leaves the request running, and "stop" closes the
  window without a further action of the person when nothing arrived.
- **SC-009**: Every song that the brief part wrote is found where the panel says it is: on the named draft line, and on the same line of a
  song that was made from a portable archive.
- **SC-010**: In the new-song window no paid answer is lost without a "discard" of the person, whichever part of the window it came from.
- **SC-011**: For each of the changes cap, price, model and connection during a running request: 1 request was sent, its answer is in the
  window. For Offline, Local only, a removed host and a withdrawn consent: 1 request was sent, and it was stopped.
- **SC-012**: Of an answer whose stream broke, every character that came is in the window, and no file holds one while transcripts are off.
  Without streaming, the body as far as it came (broken, stalled, too large up to the size limit, not readable) is handed over in full
  (test_streaming_claude, the four `unstreamed…` cases).

### Coverage of the ledger's acceptance

| Acceptance | Scenarios | Planted fault that a test has to notice |
|---|---|---|
| AC-1 new song with a short row | US1 1 to 4 | every remark refuses the song |
| AC-2 refused answer shown and saved | US2 1 to 6 | only the reasons are shown |
| AC-3 nothing lost on closing | US3 1 to 16 | the window closes without asking; the file isn't named |
| AC-4 edits with only remarks | US4 1 to 4 | the number of remarks is compared |
| Reader's faults of 2026-12-23, decided by the lead | US3 1, 8 to 11; FR-026 to FR-029 | see the second table of quickstart.md |
| Faults of the second reading, decided by the lead | US3 13 to 16; FR-030 to FR-033 | see the third table of quickstart.md |
| Reader AA, decided by the lead | FR-007, FR-031 to FR-034, SC-012 | see the fourth table of quickstart.md |
| Lead's decision of 2026-12-23: the copy in the open song is announced | US3 12; FR-021 | the panel isn't told which song is open |
| Found with it: calls were in no song's record | FR-022 | the API session that was made before a song was opened stays in use after it was opened |

## Assumptions

- MG-4253 gives the filling rule and the warning's text. This feature changes neither.
- MG-3939 is finished on its own branch (5d5cefd573) and goes into the same round. The two are merged into one rule (FR-016 to FR-019). Its
  demand to store the text of an API answer before any check is replaced by the lead's ruling of 2026-12-22: nothing is stored by itself on
  the API route.
- Whether answers of the API should be stored by default is a question for the owner, with this consequence: without it, a crash or a power
  cut loses a paid answer. Until then they aren't.
- "Paid" means every answer of a real AI, also one that a subscription covers.
- An open song can't be exchanged for another in the same window, so closing the studio is the only way to leave it. A song can be opened
  while the new-song window is there, because that window starts without one.
- `midi-export` also prints notes about how well a song uses the format. They aren't findings of the chart reader and never refused a song,
  so the preview doesn't list them.
- A layer that names an unknown section is an error for `midi-export`, but the song's import has always accepted it. The panel goes on
  accepting it and now names it among the remarks.
- The brief part of the panel (sentence, brief, song) goes on writing the AI's song to a draft line of the open song before the check. This
  feature says it and doesn't change it. The song factory isn't changed.
- Tests use stand-in answers and made-up songs. No test contacts an AI.
- `networkSettingsChanged` still ends the composer's chain when only a host was added (older, MG-4071, outside FR-032, which speaks of the
  panel). That is against the lead's general rule that only a forbidding change stops a request; it is a separate item with its own id from
  the lead (reader AA 8), not repaired here.
