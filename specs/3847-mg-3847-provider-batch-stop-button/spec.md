# Feature Specification: Stop button for a provider batch in the provider window (MG-3847)

**Feature Branch**: `feat/g-findings-2`
**Created**: 2026-12-21
**Status**: Draft
**Input**: Ledger MG-3847: "The provider window can start a batch but has no way to stop it. Add a Stop action with a keyboard route and an accessible name; it cancels the queued sends, never resends, and records what was sent and what was cancelled." AC-1: "with a mock provider, Stop during a batch cancels the queued sends, nothing is resent, and the record lists sent and cancelled items; the action has a shortcut and an accessible name; a planted resend is caught".

## Clarifications

### Session 2026-12-21

- Q: Which provider result counts as answered when the batch is stopped? → A: Any result the provider returned for the request other than its "cancelled" result (a success or a request error) counts as answered: the provider processed it. No result, or the cancelled result, counts as cancelled.
- Q: Where is the per-request outcome kept? → A: In the existing batch record, as an `outcome` field (`answered` or `cancelled`) on each request, written only on a record in state `cancelled`.
- Q: What does the planted resend look like? → A: A copy of the stand-in server's request list with one extra batch submission added after the Stop; the resend check (count of submissions after the Stop) must report it, while the real list reports 0.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Stop an open batch (Priority: P1)

A person sent a batch from the provider window (Batch route group) and changes their mind while the provider is still working on it. They press Stop (or its shortcut). The window asks the provider once to cancel the batch, reads once what the provider still returns, and closes the batch. Requests the provider had already answered keep their answers and costs; requests it had not processed are marked cancelled. Nothing is sent again.

**Why this priority**: it is the whole feature: without it a sent batch can only be waited out.

**Independent Test**: against a stand-in server on 127.0.0.1, send a batch, press Stop: exactly one cancel request and no second submission reach the server; the window says the batch was stopped and names the answered and cancelled requests; the kept record is in state cancelled and marks each request answered or cancelled.

**Acceptance Scenarios**:

1. **Given** an open batch whose request the provider has not processed, **When** the person presses Stop, **Then** one cancel request goes to the provider, no batch is submitted again, the batch is no longer open, the record's state is `cancelled` and its request is marked `cancelled`, and the window note says it was cancelled.
2. **Given** an open batch whose request the provider had already answered before the cancel took effect, **When** the person presses Stop, **Then** the answer is kept and shown, the request is marked `answered` in the record, and its cost is booked as for a finished batch.
3. **Given** a stopped batch, **When** the person presses Send, Stop or Get results again, **Then** nothing is sent (no new offer was accepted; Stop and Get results are disabled with no open batch).
4. **Given** a planted resend (a submission recorded after the Stop), **When** the test's resend check reads the stand-in server's requests, **Then** it reports the resend (the check is shown to catch it).

---

### User Story 2 - Reach Stop from the keyboard and assistive technology (Priority: P1)

A person who uses the keyboard or a screen reader reaches Stop like the other batch controls: it is in the tab order after Get results, has an accessible name saying what it does, and has a shortcut (Alt+W) that works while focus is inside the provider window and takes no menu access key (File F, Edit E, Generate G, Tools T, Transport N, View V, Help H).

**Why this priority**: the ledger acceptance names the shortcut and the accessible name.

**Independent Test**: focus a control in the provider window, press Alt+W with an open batch: the batch is stopped; the button's accessible name and description name the action and the shortcut; no menu title uses B as its access key.

**Acceptance Scenarios**:

1. **Given** focus inside the provider window and an open batch, **When** Alt+W is pressed, **Then** the batch is stopped exactly as by the button.
2. **Given** no open batch, **When** Alt+W is pressed, **Then** nothing is contacted.

### Edge Cases

- The provider address changed since the batch was sent: Stop contacts nothing, the batch stays open and the note says so (the existing "sent to another address" rule).
- The provider cannot be reached for the cancel: the cancel is asked once only; the batch is closed and every request whose answer was not read is booked at its worst case and marked cancelled (the existing close-on-cancel rule).
- Several open batches (one per earlier send): Stop stops each of them once.
- The window is busy with another provider call: Stop is disabled until it ends.
- A record of a batch from before this feature (no per-request outcome) reads as before; a finished batch's record is unchanged byte for byte.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Batch route group MUST have a Stop button ("Stop the batch (Alt+W)"), enabled only while a batch is open and the window is not busy.
- **FR-002**: Stop MUST ask the provider to cancel each open batch exactly once, read its results once, and close the batch; it MUST NOT submit any batch or request.
- **FR-003**: After Stop, each request of the batch MUST be recorded with `outcome` `answered` (the provider returned a result other than its cancelled result) or `cancelled` (no result, or the cancelled result), in the kept batch record, which is saved in state `cancelled`.
- **FR-004**: The window note MUST say which requests were answered and which were cancelled.
- **FR-005**: The record of a finished batch MUST NOT change (the outcome mark is written only on a stopped batch); records without the mark MUST read as before; a mark other than `answered` or `cancelled` makes the record invalid.
- **FR-006**: Stop MUST have the accessible name "Stop the open batch; nothing is sent again", an accessible description naming the shortcut, and a shortcut Alt+W scoped to the provider window.
- **FR-007**: Answered requests MUST be booked as for a finished batch; cancelled ones at their worst case (unchanged cancel booking).

### Key Entities

- **Batch record**: the kept record of a batch (existing); gains an optional per-request outcome mark on stopped batches.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test, Stop produces exactly 1 cancel call and 0 further submissions to the stand-in server.
- **SC-002**: In two stopped batches (the provider returns a cancelled result in one and an answer in the other), the record marks the request `cancelled` and `answered` respectively; the record of a finished batch has no `outcome` field and is byte-identical to before.
- **SC-003**: The planted resend is reported by the resend check in 1 of 1 runs.
- **SC-004**: Alt+W stops the batch, and the accessible name is non-empty and different from every other control's name in the window.

## Assumptions

- The provider window's batch holds the requests of its offer (today the status-check request); the feature covers any number of requests in the batch.
- "Sent" in the ledger text means a request the provider answered; every request of a batch is submitted together, so "cancelled" means the provider never processed it.
- Only the stand-in server on 127.0.0.1 is used; no real provider is contacted.
- Stopping a submission in flight (the window busy sending) is out of scope: Stop is disabled while busy, and an uncertain submission keeps its existing handling.
