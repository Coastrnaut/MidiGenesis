# Feature Specification: Write works in a song made from an AI chart (MG-4447)

**Feature Branch**: `feat/mg-4447-write-in-an-ai-song`

**Created**: 2026-12-23

**Status**: Draft

**Input**: Lead, 2026-12-23 15:55 (MG-4447, widened): "Write of the brief part stores its song on a draft line that starts from
the open song. The owner's rule of MG-3573 refuses that for a song made from an AI chart, so in such a song Write always pays and
is always refused. Write must work there: storing on the run's own draft line is the proposal the rule asks for; the main line
changes only at Apply, as today. Only if it can't be stored: refused before the send."

## Background

The brief part of the AI panel turns a sentence into a brief and then, with **Write**, asks the AI (the Claude API or Claude
Code) for a whole song. The studio stores that song on a draft line of the open song that belongs to this one run (the run's
draft line), checks it, and offers **Apply** (the main line takes it) and **Discard** (the main line stays as it is).

The owner's rule of 2026-12-13 (MG-3573) says that notes an AI wrote in an MG Chart are never overwritten by an engine, an
agent or a script unless the person accepts the change. The run's draft line starts as a copy of the open song. When the open
song was made from an AI chart, the AI's new song replaces those copied notes on the draft line, and the rule refuses that
too. So in such a song Write sends the request, the AI's answer is paid for, and the store is always refused with
`ws.service.ai_notes_protected`. The answer is kept in the window, but no song can be made.

The draft line is exactly the proposal that the rule asks for: nothing on the main line changes until the person presses
Apply. This feature lets the run's own draft line take the AI's song, and keeps the rule everywhere else.

## Clarifications

### Session 2026-12-23

- Q: Which line is "the run's own draft line"? → A: the draft line that the person's run made for itself when it started
  (its name is `brief/` and the run's id), marked as that run's line when it is made. A draft line made in another way, or
  made for another run, is not the run's own line, even if its name looks the same.
- Q: Does the run's own draft line take every later change of an agent? → A: no. It takes the run's writer once, while it
  still holds only the copy of the open song it was made from. Any later change by an engine, agent or script over AI notes on
  it is refused as today.
- Q: What is refused before the send? → A: every reason the song could not be stored on the run's draft line that is known
  before the answer exists: the song is open read-only, the draft line isn't the run's own (or no longer only the copy), the
  open song holds locked material that a new song would replace, or any other refusal of the store for a song of this run.
  Then Send is off, the reason is shown before Send, and nothing is started or requested.
- Q: Who may make a line that carries a run's mark? → A: only the person, when their own run starts (the person's step,
  in the studio or its headless twin). An agent, the system or a script that makes a draft line never gives it the mark,
  and no later change can add the mark to an existing line.
- Q: Do the store's other checks still apply on the run's own line? → A: yes, all of them, unchanged (locks, stale base,
  read-only song, declared scope, an agent never on the main line). Only the AI-notes rule gives way, and only for the run's
  first song on its own line.

### Session 2026-12-31 (brought onto main; research's sentences of 2026-12-25)

- Q: MG-4740 asks for the locks on its own now. Which question comes first? → A: MG-4740's lock question (`proof_e.locked`, on the
  main line and on the run's line), then whether the song could be stored. Both are asked before the preview and again right
  before the send.
- Q: Does a read-only song stop the AI brief step too? → A: yes, as a lock does: no run, no preview and no send, with
  `ws.service.read_only`. It is asked once more at the last moment before the request leaves, after the questions about cost and
  consent.
- Q: What becomes of a preview when Send is refused? → A: it stays, as MG-4740 has it. Nothing goes out by itself; when the
  reason is gone the person may press Send again, and the same checks run again. This replaces "asks for a new preview" in User
  Story 2, scenario 3, and in FR-005, for a lock and a read-only song.
- Q: A lock that is put on the main line after the run started? → A: it refuses Write before the send (MG-4740). The older note
  that it doesn't reach the run's line no longer holds.
- Q: What about a song with private marks (MG-4303)? → A: an AI's whole new song would drop the marks, so the store refuses it.
  The stand-in is refused for the same reason, so nothing is sent.
- Q: Can something still fail after the send? → A: yes, a failure of the disk or an answer that is too large. Then the answer stays
  shown as MG-4260 says, and nothing is sent again.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write makes a song in a song made from an AI chart (Priority: P1)

A person opens a song that was made from an AI chart (for example one the AI composed earlier), types a sentence in the brief
part, gets the brief and presses **Write**, then **Send**. The AI's song is stored on the run's own draft line and shown with
Apply and Discard, as in an empty song. The main line is unchanged until the person presses Apply.

**Why this priority**: today the person pays for every Write in such a song and never gets a song; it is money lost on each try.

**Independent Test**: a song imported from an AI chart, a stand-in AI that answers a clean chart, on each route (Claude API,
Claude Code); count the sends and compare the main line before and after.

**Acceptance Scenarios**:

1. **Given** a song made from an AI chart, **When** the person writes and sends, **Then** the AI's song is on the run's draft
   line, the run says the song is ready, there was exactly one send, and the main line is byte for byte as before.
2. **Given** that ready song, **When** the person presses Apply, **Then** the main line takes the song as one new version
   recorded as the person's, as Apply does today.
3. **Given** that ready song, **When** the person presses Discard, **Then** the main line is byte for byte as before, and the
   draft line keeps the AI's song and the send records.
4. **Given** an empty song (no AI chart), **When** the person writes and sends, **Then** everything happens as today: one send,
   the song on the draft line, Apply and Discard as before.
5. **Given** a song made from an AI chart and an answer whose chart has errors, **When** the studio offers the repair request
   and the person confirms it, **Then** the repair is sent once and its song is kept on the run's draft line, as in an empty song.
6. **Given** each of the routes Claude API and Claude Code, **When** scenarios 1 to 3 run, **Then** the outcome is the same.

---

### User Story 2 - A Write that can't be stored sends nothing (Priority: P1)

When the song of a Write could not be stored on the run's draft line, the person learns it before anything is sent: Send is
off, the reason is shown, and no request goes out and nothing is paid.

**Why this priority**: a send whose answer can only be refused costs money for nothing.

**Independent Test**: a song that is open read-only, and a song with a locked track; press Write; count the provider starts
and the requests (both zero) and read the reason.

**Acceptance Scenarios**:

1. **Given** a song whose locked material a new song would replace, **When** the person presses Write, **Then** the preview
   says why the song can't be stored, Send is off, and no provider is started and no request is made.
2. **Given** a song that is open read-only, **When** the person presses Write, **Then** the same: reason shown, Send off,
   zero starts and zero requests.
3. **Given** a preview that could be stored, **When** the song can't take it any more before Send (it is now open read-only),
   **Then** Send sends nothing, says why, and asks for a new preview. (A lock added to the main line after the run started
   doesn't reach the run's draft line, which was already made; the song is stored there, and Apply meets the lock as today.)

---

### User Story 3 - The owner's rule holds everywhere else (Priority: P1)

Notes an AI wrote stay protected on the main line and on every line that isn't the run's own draft line.

**Why this priority**: the owner's rule of 2026-12-13 must not be weakened by this repair.

**Independent Test**: in a song made from an AI chart, an agent's change over the AI notes on the main line, on another draft
line, on a draft line of another run, and on the run's own line after its first song; each is refused with
`ws.service.ai_notes_protected` (or, on the main line, as an agent change of the main line), and nothing is stored.

**Acceptance Scenarios**:

1. **Given** a song made from an AI chart, **When** an engine, agent or script changes AI notes on the main line, **Then** it is
   refused as today and nothing is stored.
2. **Given** a draft line that the person made by hand, or that another run made, **When** an agent writes a new song there
   claiming this run, **Then** it is refused as today.
3. **Given** the run's own draft line that already holds the run's song, **When** an agent writes over those notes again,
   **Then** it is refused as today.
4. **Given** a draft line that an agent or a script made, **When** it tries to give that line a run's mark (at its making or
   later), **Then** the line carries no mark, and a song written over AI notes there is refused as today.

### Edge Cases

- A run's draft line was made by an older program, without the mark: it is not the run's own line by this rule. Write in a
  song made from an AI chart is then refused before the send (User Story 2), never after it.
- The draft line was archived or deleted after the preview: Send sends nothing and says why (the run can't store its song).
- The person writes on the main line between the preview and Send: Send asks for a new preview as today (stale run).
- The stand-in AI (mock) is used: the same rules apply; a stand-in costs nothing, but the counts are the same.
- A song with chart notes and no AI writer recorded (an imported chart without the writer): it isn't protected today, and
  this is unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the person's run starts, its draft line MUST be marked as that run's own line, together with the run's id,
  in the same step that makes the line. A line made any other way, or by anyone but the person, MUST NOT carry the mark, and
  the mark MUST NOT be added to a line that already exists.
- **FR-002**: The store of the run's song (the first song the run's writer stores) MUST be accepted on the run's own draft
  line when that line still holds only the copy of the open song it was made from, even when the copied notes were written by
  an AI. The main line MUST NOT change by it. Every other check of the store (locks, stale base, read-only song, declared
  scope) MUST apply unchanged.
- **FR-003**: Every other change that alters notes an AI wrote MUST be treated as today (MG-3573): on the main line, on a draft
  line without the mark, on a line marked for another run, on the run's own line once it holds anything but the copy, and by
  any change that is not the run's writer storing the run's song.
- **FR-004**: Before Write's request is shown for Send, the studio MUST check whether a song of this run could be stored on its
  draft line. When it could not, the preview MUST say why in words, Send MUST be off, and no provider MUST be started and no
  request made (zero starts, zero requests). The refusal never resends anything later by itself and never switches to
  another route or provider; the person decides what to do next.
- **FR-005**: Send MUST repeat the check of FR-004 right before the request goes out; when it fails then, nothing is sent or
  booked, and the window asks for a new preview with the reason.
- **FR-006**: Apply and Discard MUST work as today for the song on the run's draft line: Apply makes one new version on the
  main line as the person's change, Discard leaves the main line unchanged.
- **FR-007**: The repair request of a song whose chart has errors MUST work in a song made from an AI chart as it does in an
  empty song.
- **FR-008**: The same rules MUST hold on both routes of the brief part, the Claude API and Claude Code.
- **FR-009**: An empty song or a song without AI-written notes MUST behave as today: one send, the song on the draft line.

### Key Entities

- **Run's own draft line**: the draft line a person's run makes for itself when it starts; carries the run's id as its mark.
- **Run's song**: the whole song the AI wrote for this run, stored once on the run's own draft line.
- **AI-written notes**: notes of an MG Chart song whose writer is recorded (MG-3573); protected by the owner's rule.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a song made from an AI chart, a Write on each route ends with the song on the run's draft line in 1 of 1 tries,
  with exactly 1 send, and the main line is identical byte for byte before and after (Apply not pressed).
- **SC-002**: In each case of User Story 2, 0 providers are started and 0 requests are made, and the reason is on screen
  before Send.
- **SC-003**: Each case of User Story 3 is refused, with 0 versions stored.
- **SC-004**: Three planted faults are each caught by at least one test: the rule switched off on the main line; the rule
  switched off on a draft line that isn't the run's own; the check of FR-004 left out so that the refusal comes only after the
  send.
- **SC-005**: The tests of the brief part that pass today on an empty song still pass.

## Assumptions

- Apply of a run's song is the person's own step and is accepted by the owner's rule today; this feature doesn't change it.
- The repair request keeps its result as a kept candidate on the run's draft line, not as a stored version, so FR-002's single
  store covers it.
- The check of FR-004 can't know the AI's answer; it uses a stand-in song of the same kind (a whole song by this run's writer)
  for the store's rules. A refusal that depends on the answer itself (for example a song too large) still comes after the send,
  as today, and the answer stays in the window (MG-4260).
- The mark is kept in the song's own record of the line, so it holds after the song is closed and opened again.
