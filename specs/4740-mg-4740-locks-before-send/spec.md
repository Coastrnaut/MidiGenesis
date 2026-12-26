# Feature Specification: Locks are checked before an AI request for a song change is sent

**Feature Branch**: `feat/mg-4740-locks-before-send`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4740 (money fix): "A request to the AI for a song change is refused before it is sent and paid for when the locks of the song
would refuse every possible answer. The refusal names the lock and says how to go on. It is checked at the preview and again at the moment
of sending. Sends whose answer could still be stored go through. A paid reply is kept as today."

## Background (facts at integ/rolling a29f9a7077, read in the code)

- **Write**: the checks before a brief or write send look at open sends, repeated steps and the send limit, never at locks
  (`src/orchestration/sentence_song.cpp:45-54`). The run works on a copy of the song, locks included. After the paid reply the new song
  is refused, because only the person may change locks (`src/workspace/service.cpp:632-634`). With the AI brief that is two paid requests.
- **Create** (AI verbs tab): the request builder is not given the open song. Apply replaces the open song and is refused when it holds a
  lock (`src/gui/ai_verb_panel.cpp`, applyResult; `src/workspace/chart_project.cpp:138-158`).
- **Section edit** and **Global change**: the builder writes the locks into the request text (`src/ai/verbs.cpp:634-691`) but sends also
  when everything selected is locked. The reply is refused afterwards as `regen.lock_violation` (`src/ai/verb_reply.cpp:373-385`, 508).
- **Vary, Regenerate, Revise** of marked bars through a provider: the target leaves out locked tracks (`src/orchestration/contextual_actions.cpp:311`),
  but a locked section or region lock over the bars is only found in the answer (`src/orchestration/result_ingestion.cpp:135-137`, 640).
- **AI song page, repair turn**: when the first plan is not valid, a second paid request goes out by itself, and nobody looks at the locks again
  (`src/gui/ai_song_flow.cpp`, onReply). A lock set while the first answer was under way is noticed only after the second request is paid.
- MG-4043 (passed) already does this for the first plan request of the AI song page, and MG-1316 for its retry. MG-4357 (open) is about the specialist roles of a composer
  session. This feature covers the requests that none of them covers.

## Clarifications

### Session 2026-12-25

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: When is a partly locked selection refused? → A: Only when no change within the reach could be stored. If one lane, bar, note or field is free, the
  request goes out; the locks are named in its text as today.
- Q: Which lock counts for Write: that of the open song or that of the run's working copy? → A: Both. The song is written on the working copy and
  applied to the open song; either refuses. A run is not started on a locked song, so that its copy never keeps a lock that the person has taken away.
- Q: A lock is set after the preview, but outside the reach. Is the request still sent? → A: As today: the verbs and the contextual actions refuse a
  preview of an older song version with their own message, because the answer could not be applied. Write goes on, since it replaces the song and is
  refused by any lock.
- Q: What does the offline Write do on a locked song? → A: It stays as it is. It costs nothing, and Apply names the lock.
- Q: Which of two refusals comes first, the lock or a missing AI connection? → A: As in each place today: with no AI connected nothing is sent anyway.

Second session, after the outside judge read the feature:

- Q: A request waits for another AI request, for a rate limit or in a paused session. When is the lock asked? → A: Last: when its turn has come, after each wait and
  after every question that the program or the AI connection asks. After Resume it is asked again. Stopped, paused and locked are three different answers.
- Q: What becomes of a request that was already recorded when the last question refuses it? → A: It is recorded as not sent, as in MG-4749; never as unknown,
  answered or possibly charged. Where the lock is found before the record, there is no record.
- Q: What does a refused repair say about sending? → A: That the repair request was not sent. It does not say that nothing was sent, because the first request was.
- Q: Who closes the routes that this feature leaves out? → A: Generate > Compose with an AI: MG-4883. The part of the song of each role of a composer session: MG-4357.
- Q: What is asked when the newest edits of the window cannot be stored, or the song cannot be read, at that moment? → A: Nothing is sent, and the message says why.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write on a song with a lock costs nothing (Priority: P1)

A person has locked the Lead track of the open song, types a sentence in the AI verbs tab and presses Write. A new song would take the place
of the locked music, which the song refuses in every case. The window says at once which lock is in the way and what to do. Nothing is sent.

**Why this priority**: today one or two paid requests give no song, every time.

**Independent Test**: lock one track, press Write with a counting stand-in for the AI, read the message, the count and the song's records.

**Acceptance Scenarios**:

1. **Given** a song with a locked track, **When** the person presses Write, **Then** the AI gets 0 requests, the song holds no record of a
   sent request, and the message names the track and says how to go on.
2. **Given** the same song, **When** the person asks for the AI brief, **Then** it is refused in the same way, before the brief is paid for.
3. **Given** a prepared brief or write request on a song without locks, **When** a lock is set before the person presses Send, **Then** 0
   requests are sent, no sent request is recorded, and the message names the lock.
4. **Given** a refusal of scenario 1, 2 or 3, **When** the person unlocks what the message names and asks again, **Then** exactly one request is sent.
5. **Given** a written song with chart errors, **When** a lock is set before the repair request, **Then** the repair request is not sent and the
   written song stays on its draft line, as today.
6. **Given** a song with a lock and the verb Create, **When** the person presses Prepare, **Then** it is refused as in scenario 1.
7. **Given** a plan request of the AI song page under way, **When** a lock is set that no plan from this brief can keep, and the first answer turns out not to be
   valid, **Then** no repair request is sent or recorded, the message names the lock, and the first answer is kept with its reasons (Show refused plan).
8. **Given** a Write that was sent and paid for, **When** its repair request is refused because of a lock, **Then** the text in the window says that the repair request
   was not sent, and nowhere says that nothing was sent.
9. **Given** the AI connection asks a question of its own after Send (what goes out, or permission), **When** a lock is set while that question is open, **Then** 0
   requests are sent and the attempt, if it was recorded, is recorded as not sent.
10. **Given** an earlier paid answer shown in the window, **When** the next Send is refused because of a lock, **Then** the earlier answer is still shown.

---

### User Story 2 - A change of locked bars or lanes costs nothing (Priority: P1)

A person selects a section and asks for a Section edit, or marks bars and chooses Vary or Regenerate with an AI. When everything that the
request may change is locked, the request is refused before it is sent, with the name of the lock.

**Why this priority**: the answer is refused in every case, after it was paid for.

**Independent Test**: lock the section, prepare the request with a counting stand-in, read the message and the count.

**Acceptance Scenarios**:

1. **Given** a locked section, **When** the person prepares a Section edit in it, **Then** 0 requests are sent and the message names the section.
2. **Given** a selection whose lanes are all locked tracks, **When** the person prepares a Section edit, **Then** the same holds and the message
   names the tracks.
3. **Given** bars in a locked section, or under a region lock that covers them, **When** the person asks for Vary, Regenerate or Revise through a
   provider, **Then** no preview is offered to send, 0 requests are sent, and the message names the lock.
4. **Given** a song in which every note is locked for the chosen fields, **When** the person prepares a Global change, **Then** it is refused.
5. **Given** a prepared request, **When** the person locks the section before Send or Create, **Then** 0 requests are sent and the message names
   the lock.
6. **Given** an action that asks for several alternatives, **When** a lock is set after the first answer, **Then** no further request is sent,
   and the first answer stays stored.
7. **Given** another AI request is running and Vary, Regenerate, Revise or a plan request of the AI song page waits for its turn, **When** a lock is set and the turn comes,
   **Then** 0 further requests are sent, the window names the lock, and the turn is free for the next request.

---

### User Story 3 - A lock somewhere else does not get in the way (Priority: P1)

A person has locked the Bass and the first chorus, and asks for a change of the Lead in the second verse. The request is sent as before.

**Why this priority**: a check that refuses too much would take the locks' use away: people lock what is finished and go on with the rest.

**Independent Test**: lock another track and another section, send a Section edit and a Vary, count one request each, and compare the bytes of the
request with those of today.

**Acceptance Scenarios**:

1. **Given** a lock on a track or section outside the selection, **When** the person sends a Section edit, Global change or contextual action,
   **Then** exactly one request is sent, with the same bytes as before this feature.
2. **Given** a selection that is partly locked (one of two lanes, some of the bars, some notes), **When** the person sends, **Then** the
   request goes out.
3. **Given** any lock, **When** the person asks a question about the song (Ask), **Then** the request goes out.
4. **Given** a song without locks, **When** any request is made, **Then** its bytes and records are those of before.

### Edge Cases

- The stored region locks cannot be read: the song refuses every change, so every request for a change is refused before sending.
- The selection holds no notes that a Global change could alter, or no field the check can try: the locks are not the reason, so the request
  is not refused by this check.
- The offline engines cost nothing; their previews and results stay as they are.
- A request waits for a rate limit, or a composer session is paused: the lock is asked after the wait and after Resume. A session is stopped by this only when its region
  locks cannot be read, because a role may add tracks and bars; the part of each role is MG-4357.
- The window is closed while a request waits: nothing is sent, and the window closes without waiting for ever.
- Only a chord is locked: a new song is refused; a change of notes under the chord goes out.
- A song holds the most region locks that it can (256): SC-006 holds for it too.
- A lock is set while the request is under way: the money is spent. The reply is kept as today when the song refuses it.
- The song cannot be read at the moment of sending: nothing is sent, as today.
- A run that was started while the song was locked: its working copy would stay locked after the person unlocks the song. No such run is started.
- A new song in the new-song window: that song is new and has no locks; nothing changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before a request to an AI for a song change is offered for sending, the program MUST check whether at least one change within the
  request's reach could be stored in the song with its locks as they are. Covered: the AI brief, Write, Create, Section edit, Global change,
  and Vary, Regenerate and Revise through a provider. The repair request of a plan on the AI song page is checked at the moment of sending (FR-006).
- **FR-002**: The answer MUST come from the same lock rule that decides at the commit (MG-3931), asked with trial changes. No second rule is written.
- **FR-003**: When no change could be stored, the request MUST be refused: nothing sent and nothing charged. Found before the request is recorded, the refusal leaves no record of a
  sent request and no budget reserved. Found after that, the request MUST be recorded as not sent and any reserved budget given back; it MUST NOT count as sent, unknown,
  answered or possibly charged.
- **FR-004**: The refusal MUST name the locks in the way (track, section, region, chord or notes, with bars where they have any) and say how to go
  on. It MUST NOT show the reason that the person wrote for a region lock. It says "Nothing was sent" only when that is true of the whole action; a refused repair says
  that the repair request was not sent.
- **FR-005**: The AI brief MUST be refused under the same condition as Write, since a brief without a Write is of no use here.
- **FR-006**: The check MUST be made again at the moment of sending, with the locks as they are then, for each request: brief, write and its repair, the verbs, each
  request of a contextual action, and the first, repeated and repair request of a plan on the AI song page. The moment of sending is when the request's turn has come,
  after each wait (another request, a rate limit, a pause) and after every question. The newest edits in the window are stored first. A refusal ends this request only and
  frees its turn at once.
- **FR-007**: A request whose answer could still be stored MUST go through, with the same bytes as before.
- **FR-008**: Ask MUST NOT be refused because of locks.
- **FR-009**: A reply that was paid for MUST be kept as today when the song refuses it after all.
- **FR-010**: Each route that sends a request for a song change MUST be listed with the place where it checks locks; a route that does not is
  named with the feature that will close it (MG-4883 for Generate > Compose, MG-4357 for the roles of a composer session).
- **FR-011**: The check MUST never contact an AI, change the song or store anything.

### Key Entities

- **Lock**: a mark on a track, section, chord, note or region of a song that keeps its music from being changed.
- **Reach**: what the answer to a request may change: the whole song, or tracks, bars, notes and fields.
- **Trial change**: one smallest change within the reach, made on a copy only to ask the lock rule. Never stored, shown or sent.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a lock that covers the reach, 0 requests are sent and 0 requests are recorded as sent in 10 of 10 kinds of request (brief, Write,
  repair of Write, Create, Section edit, Global change, Vary, Regenerate, Revise, repair of a plan), and each message names the lock.
- **SC-002**: With a lock outside the reach, exactly 1 request is sent, byte for byte as before, for Section edit and for Vary.
- **SC-003**: With a lock set between preview and send, 0 requests are sent for Write, Section edit and Vary. With a lock set during the first plan
  request, 0 further requests are sent and the first answer is stored. With a lock set while Vary, Regenerate, Revise or a plan request waits for its turn, that request is
  sent 0 times.
- **SC-004**: Each check that is taken out makes at least one named test fail.
- **SC-005**: The person sees the refusal in the window after pressing the real button, in one test through the window.
- **SC-006**: The check of a song of 10,000 notes with every section locked takes less than 1 second, and so does that of the same song with 256 region locks side by side.

## Assumptions

- The person's own way on is unlocking; the program does not offer to unlock by itself.
- MG-4043 keeps the first plan request of the AI song page, MG-1316 its retry, and MG-4357 the roles of a composer session; none is changed here. This
  feature adds the check before the repair request and at the moment of sending, with the same test of the plan that MG-4043 made.
- The last question before each request is asked where MG-4749 asks whether the session may go on (merged into this branch); its order is stop, pause, lock.
- Generate > Compose with an AI keeps the paid song when a lock refuses it (MG-3935), so the money is not lost there; MG-4883 stops the request itself.
- The shared check before a plan request (MG-1316, branch fix/g19-ci-reds, 34a0820e4a) is merged into this branch and used as it is.
- Requests of command lines and of MCP that change a song with a live AI: the list of FR-010 records what exists.
