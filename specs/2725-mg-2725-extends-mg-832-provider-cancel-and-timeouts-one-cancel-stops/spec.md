# Feature Specification: Cancel aftermath - round changes shown, uncertain calls verified, mute answered (MG-2725)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `2725-mg-2725-extends-mg-832-provider-cancel-and-timeouts-one-cancel-stops`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2725 (R8-452; units CX008-0118, R-IDEA-7539:res1, codex-wave-009:239), a rule-8 addition to the passed
MG-832 provider cancel and timeouts, started under owner decisions 311 and 323. Residual acceptance after MG-832:
AC-1 a critique round record shows the revision count, the note diff and the rendered change; AC-2 after an uncertain
call the app verifies stored state instead of resending, with reconciliation where possible; AC-3 a mute during
generation is acknowledged within 100 ms.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Does reconciliation with stored proof need the person's decision? → A: No; it records what the workspace already
  proves (no choice is involved), so the system may write it, labelled actor `system` in its event; every call without
  proof stays for the person's retry or abandon decision.
- Q: Do the new round fields change the round record's schema version? → A: No; they are optional additions to
  `mg.critique.round/1` (as MG-2301 added `exceptions`), written for new rounds and absent in older ones.
- Q: How is a note's position in the diff given? → A: As the 1-based bar and beat of the note's onset with the track
  name, exactly as the MG-498 before/after note diff labels it (so the round diff and the candidate diff never
  disagree); pitch as a MIDI note number.
- Q: What exactly proves "never sent"? → A: The journal attempt linked to the provider call is still at its intent with
  no dispatch permit issued (MG-339 dispatch); a ledger attempt with no journal link is never reconciled as not sent.
- Q: How is the 100 ms mute bound measured? → A: On the person's thread with a steady clock, from the start of the mute
  edit call to its committed return, every one of 50 repetitions, with the scripted provider blocked in flight.

## Background

MG-832 made a cancel stop exactly one request, kept late paid answers, and recorded a request stopped after it was sent
as "sent, outcome unknown, may be charged, not resent". Three things around that stop were left open:

1. When the person stops or reviews a critique and revision loop (MG-374), each stored round record carries only note
   counts (added, removed, modified) and a revision token. The person cannot see how many revisions the loop has kept so
   far, which notes a round changed, or whether the round changed the music as it is rendered to MIDI at all.
2. An uncertain call (cancelled after it was sent, or left open by a crash) stays uncertain forever unless the person
   retries or abandons it, even when the workspace itself already holds the proof of what happened: a durable result
   that arrived and was stored, or a dispatch that never actually left. Nothing checks that stored proof, so the person
   is asked to decide on a retry that would pay twice.
3. While a generation request is in flight, the person may mute a track. Nothing guarantees that the mute is answered
   quickly; if the generation path held the song's write path, the mute would wait for the provider (up to 300 s).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what each critique round changed (Priority: P1)

The musician runs a critique and revision loop and then reads its rounds. Each round record shows, besides what MG-374
already records: the revision count (how many revisions the loop has kept up to and including this round), the note
diff of the evaluated revision (which notes were added, removed or changed, with track, bar, position, pitch and the
changed values), and the rendered change (whether the MIDI file rendered from the revision differs from the one rendered
from the version before it, with a fingerprint of each).

**Why this priority**: AC-1; without it a cancelled or finished loop cannot be reviewed round by round, and a round that
"changed notes" but renders identically (for example only an internal reordering) is indistinguishable from a real
change.

**Independent Test**: a planted offline loop of 3 rounds (2 kept, 1 rolled back) on a memory workspace; each stored
round has the right revision count, a note diff equal to an independent diff of the two versions, and a rendered
change whose fingerprints equal the fingerprints of independently rendered MIDI files.

**Acceptance Scenarios**:

1. **Given** a loop whose rounds 1 and 3 are kept and round 2 rolled back, **When** the round records are read,
   **Then** their revision counts are 1, 1 and 2.
2. **Given** a kept round that changed 3 notes, **When** its record is read, **Then** the note diff lists exactly those 3
   notes with the operation (added, removed, modified), track, bar, position, pitch and changed values, and its counts
   equal the existing added/removed/modified counts.
3. **Given** a round whose revision renders to the same MIDI file as its base, **When** its record is read, **Then** the
   rendered change says "unchanged" and both fingerprints are equal; for a round that changes a sounding note the
   fingerprints differ and it says "changed".
4. **Given** a round that changed more notes than the diff limit, **When** its record is read, **Then** the diff lists
   the first notes up to the limit in song order and says it was cut, with the full counts kept.
5. **Given** a loop recorded before this feature (round records without these fields), **When** it is read or resumed,
   **Then** it reads and replays exactly as in MG-374 (old route), and its records are not rewritten.
6. **Given** a loop cancelled while a round is being evaluated (the loop's cancel signal, as MG-832 trips it on Cancel), **When** its records are read, **Then** every round
   evaluated before the cancel keeps its full record and no record is written for the stopped round.

---

### User Story 2 - An uncertain call is checked against stored proof, never resent (Priority: P1)

A provider call ended uncertain: it was cancelled after it was sent (MG-832) or left open by a crash. Before the person
is asked to retry or abandon it, the app checks what the workspace already knows about that call, and nothing is sent:

- a durable result of that call is stored (its receipt was committed): the call is reconciled as completed, charged with
  its reported usage, and the person is told the result is already kept;
- the call's record shows it never left (no dispatch was ever permitted): it is reconciled as not sent and its charge is
  released;
- otherwise it stays uncertain, charged at its reservation, and is held for the person with the existing retry (with
  acknowledgement of a possible duplicate charge) or abandon choices.

**Why this priority**: AC-2; verifying stored state instead of resending is the no-resend rule applied to the case where
the answer is already known.

**Independent Test**: a planted ledger and journal with three uncertain calls (one with a committed receipt, one never
dispatched, one with no proof) and a scripted provider that counts sends; verification reconciles the first two, holds
the third, and the provider's send count stays 0.

**Acceptance Scenarios**:

1. **Given** an uncertain call whose result receipt is committed in the journal, **When** verification runs, **Then** the
   call becomes completed with the receipt's usage, one reconciliation event is written, and nothing is sent.
2. **Given** an uncertain call whose journal record never received a dispatch permit, **When** verification runs,
   **Then** it becomes not sent, its charge is released, and nothing is sent.
3. **Given** an uncertain call with no stored proof either way, **When** verification runs, **Then** it stays uncertain
   and charged at its reservation, it is listed as needing the person's decision, and nothing is sent.
4. **Given** verification already ran, **When** it runs again, **Then** nothing changes and no second event is written
   (idempotent).
5. **Given** a call that is completed, failed or cancelled (settled other than uncertain), **When** verification runs,
   **Then** it is never changed.
6. **Given** the call was cancelled in flight under MG-832 and the person sends a new request, **When** the new request
   goes out, **Then** the cancelled call is still not resent; only the person's new request is sent.

---

### User Story 3 - A mute during generation is answered at once (Priority: P2)

A generation request is in flight (the provider has not answered). The musician mutes a track. The mute is committed to
the song and acknowledged within 100 ms, without waiting for, cancelling or resending the generation request. When the
generation result arrives later, it is stored as a candidate against its own base and does not undo the mute.

**Why this priority**: AC-3; a mute that waits on a provider makes the studio feel frozen. The on-screen acknowledgement
(button state and status text in the studio window) is a proposed split for the studio window slot; this feature
delivers and tests the core guarantee.

**Independent Test**: a scripted provider that blocks until released runs a generation request on a worker; a mute
edit through the workspace service on the person's thread commits within 100 ms; after release, the result is a
candidate and the main version keeps the mute.

**Acceptance Scenarios**:

1. **Given** a generation request blocked in flight, **When** the person mutes a track, **Then** the mute commits and
   returns within 100 ms, measured over 50 repetitions (every repetition).
2. **Given** that mute, **When** the blocked request is released and answers ok, **Then** its result is stored as a
   candidate on its own base, the main version still has the track muted, and the provider saw exactly one send.
3. **Given** the mute, **When** it commits, **Then** the generation request was neither cancelled nor resent.

### Edge Cases

- A round with no note change (a rolled-back round whose proposal was empty): note diff empty, rendered change
  "unchanged", revision count unchanged.
- A note whose only change is velocity or duration: listed as modified with the changed values; the rendered change is
  "changed" when the MIDI file differs.
- A rendering that fails for a round: the record names the failure code in the rendered change and the round's other
  fields stand; it is never written as "unchanged".
- Diff limit: at most 64 notes per round record; more are counted, not listed.
- A receipt committed for an attempt that is not linked to the uncertain provider call is not proof; only the linked
  receipt counts.
- A receipt whose usage is unknown: the call is reconciled as completed and charged at its reservation (unknown cost
  stays named, never shown as zero).
- Verification on a read-only workspace: refused with the existing read-only error; nothing changes.
- Mock providers: reconciled calls of a mock profile stay labelled mock; never counted as a real model's results.
- A mute of a locked track during generation: refused by the existing lock rules at once (within 100 ms), not queued.
- A mute while the generation result is being committed: one of the two commits first; both are kept (the result as a
  candidate), neither is lost.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every critique round record written after this feature MUST carry the revision count: the number of kept
  rounds of the loop up to and including this round.
- **FR-002**: Every such round record MUST carry the note diff of the evaluated revision against the version it was
  evaluated on: per note the operation (added, removed, modified), track, bar, position, pitch and, for modified notes,
  the before and after values of every changed attribute (position = 1-based bar and beat as in the MG-498 note
  diff, pitch = MIDI note number); at most 64 notes in song order, with a cut flag, and counts
  equal to the record's added/removed/modified counts.
- **FR-003**: Every such round record MUST carry the rendered change: a fingerprint of the MIDI file rendered from the
  version before and from the evaluated revision, and "changed" or "unchanged"; a rendering failure is recorded as such.
- **FR-004**: The three fields are optional additions to `mg.critique.round/1` (no new schema version) and MUST be
  optional when reading (records written before this feature are never rewritten and keep their stored bytes): a round record without them MUST read, display and replay
  exactly as in MG-374 (old route), and resuming such a loop MUST NOT fail the replay check because of them.
- **FR-005**: A loop cancelled during a round MUST keep every earlier round record unchanged and MUST NOT write a record
  for the stopped round.
- **FR-006**: The app MUST offer verification of uncertain provider calls that reads only stored state (the budget
  ledger and the request journal) and sends nothing, ever.
- **FR-007**: Verification MUST reconcile an uncertain call to completed only when the request journal holds a committed
  receipt linked to that call, charging the receipt's usage (or the reservation when the usage is unknown).
- **FR-008**: Verification MUST reconcile an uncertain call to not sent only when the journal shows that no dispatch was
  ever permitted for it (its linked journal attempt is still at its intent), releasing its charge; a call with no
  journal link is never reconciled as not sent.
- **FR-009**: Every other uncertain call MUST stay uncertain and charged at its reservation, and be listed for the
  person's decision with the existing retry (acknowledgement required) and abandon choices.
- **FR-010**: Each reconciliation MUST be written in one transaction with one reconciliation event naming the proof;
  verification MUST be idempotent and MUST never change a call settled in any state other than uncertain.
- **FR-011**: Verification MUST run on the person's explicit verify command (`studio budget verify`) and, in the studio
  window (GUI split), when the person opens the pending decisions of a session; it is never followed by an automatic send, retry or provider switch. A reconciliation
  with proof is written by the system (actor `system`); calls without proof stay for the person.
- **FR-012**: A track mute edit made while a generation request is in flight MUST commit and return within 100 ms;
  provider work MUST NOT hold the song's write path while it waits for a provider.
- **FR-013**: A mute during generation MUST NOT cancel, delay or resend the generation request, and the later result
  MUST be stored as a candidate on its own base without undoing the mute.
- **FR-014**: The existing MG-832 and MG-374 tests MUST still pass unchanged; tests of this feature MUST use scripted
  providers and planted workspaces only (zero outbound connections, 0 USD) and no record may hold prompts, responses,
  credentials or paths.
- **FR-015**: Each acceptance test (`backlog.r8_452.ac01..ac03`) MUST include a planted case that reverts to the
  MG-832/MG-374 behaviour (fields absent, reconciliation without proof, a write held across the send) and fails.

### Key Entities

- **Round change summary**: revision count, note diff (bounded list of note changes with a cut flag), rendered change
  (two fingerprints, changed or unchanged, or a rendering failure).
- **Verification verdict**: per uncertain call: reconciled completed (with the linked receipt), reconciled not sent, or
  held for the person; plus the reconciliation event.
- **Mute during generation**: a track mute edit committed on the song while a provider request is in flight.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a planted 3-round loop, 100% of round records carry a revision count, note diff and rendered change
  equal to independently computed values.
- **SC-002**: An MG-374-era loop reads and resumes with identical results (0 records rewritten).
- **SC-003**: Verification over a planted set of uncertain calls reconciles every call with proof, holds every call
  without proof, and the provider receives 0 sends in 100% of runs.
- **SC-004**: A second verification run changes nothing (0 new events).
- **SC-005**: In 50 of 50 repetitions a mute during a blocked generation request is acknowledged within 100 ms.
- **SC-006**: All existing MG-832 and MG-374 tests pass unchanged.

## Traceability

- AC-1 → User Story 1, FR-001..FR-005, SC-001, SC-002 (test `backlog.r8_452.ac01`).
- AC-2 → User Story 2, FR-006..FR-011, SC-003, SC-004 (test `backlog.r8_452.ac02`).
- AC-3 → User Story 3, FR-012, FR-013, SC-005 (test `backlog.r8_452.ac03`; studio-window acknowledgement is a split).
- Old route, regressions and planted faults → FR-004, FR-014, FR-015, SC-002, SC-006.

## Assumptions

- "Rendered change" means the MIDI file the product exports from a version (the same export the person uses); audio
  rendering is out of scope (no audio in tests).
- The fingerprint is a content hash of the rendered MIDI bytes; it identifies, never judges, the music.
- "Revision count" counts kept rounds; rolled-back rounds still carry their own note diff and rendered change of the
  evaluated proposal, so the person sees what was tried.
- Proof for reconciliation comes only from this workspace's own records; no provider is asked about a request (the
  providers in use offer no lookup, and asking would be an outbound call).
- The studio window's mute button state, status text and the display of the new round fields and verification
  verdicts are a GUI split for the studio window slot; this feature delivers the core records, the verification and a
  CLI read-out.
- Dependencies: MG-832 (pass), MG-374 critique loop, MG-498 before/after note diff, MG-485 budget ledger, MG-339/341
  request journal.
