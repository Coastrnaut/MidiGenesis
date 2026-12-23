# Feature Specification: A reply saved before a crash is recovered without a resend (MG-1373)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1373-mg-1373-privacy-provider-song-workspace-system-persist`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1373 (source CAP-0087, unit R-IDEA-43334; started under owner decisions 311 and 323). Capability:
"reconcile dispatched request crash recovery" for the system on the song workspace. Ledger acceptance: "Inject crash
after durable dispatch before result, and separate crash after valid output before checkpoint. On reopen book unknown at
bound, validate output/hash/identity, recover without replay. Plant stale prior-run output." Test name from the ledger
source: `backlog.cap_0087.ac01_reconcile_dispatched_request_crash_r`.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization (decisions
311 and 323), not owner approvals.

- Q: Which run identity must the receipt match? → A: The record's run id; when the folder has a run id file, the
  receipt must match it too. A record without a run id (a folder from before run ids) matches only a receipt without one.
- Q: When does recovery run? → A: Where it runs today: when a runner opens the folder (the start of `factory run` and its
  resume); no new command is added, and a live runner's folder is never recovered.
- Q: How does a recovered song count when the run reports its end? → A: As finished (replied, or held for a person when
  the receipt says held), never as open or uncertain, so `factory rerun` is not suggested for it.
- Q: Is the receipt removed after the record is rewritten? → A: No. It stays in the attempt folder; once the record is
  rewritten the record is the outcome and the receipt is only evidence (MG-1333's end check compares the two).
- Q: What happens when the receipt cannot be saved? → A: The runner goes on and rewrites the record as today, and logs a
  `receipt_unsaved` event; if it then also dies before the record, the song is uncertain (the old route, FR-007).

## Background

A paid song batch (a factory run folder) keeps one attempt folder per song request. Before sending, the runner writes
the attempt's record in the state "sending" with its spend reservation; after the reply it saves the reply text and then
rewrites the record with the outcome (the checkpoint). If the runner dies between those two writes, the next opening of
the folder sees only "sending" and marks the song uncertain: the reply that was received, paid for and saved on disk is
ignored, and the only way forward is a person's rerun, which pays a second time. When the runner dies before any reply,
marking the song uncertain and counting it at its worst-case cost is right and stays as it is.

The workspace request journal (in-app sessions) already stores a validated reply and its checkpoint in one transaction,
so there is no moment there when a reply is on disk without its checkpoint; its crash rule (a dispatched request without
a stored reply becomes uncertain, never resent) is unchanged and is not part of this feature.

## Who runs what

- Paid batches are operator-run and are never started by this feature or its tests. Everything here is the runner's own
  writing and the recovery when a folder is opened again; tests use planted routes and planted folders only, with no
  model, program or connection.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reply saved before the crash is kept, checked and not sent again (Priority: P1)

The runner received a valid reply for song 1, saved it, wrote a small reply receipt naming the request and the reply,
and died before it rewrote the record. When the folder is opened again, the system checks the receipt against the
attempt (same run, same song, same attempt, same request) and the saved reply against its recorded hash and route, and
then records song 1 as replied from disk. Nothing is sent again, and the song's spend stays counted at its bound because
its usage was never settled.

**Why this priority**: it is the case the acceptance adds; without it a received reply is paid for twice.

**Independent Test**: a planted route answers song 1, the final record write is made to fail (the crash point), and the
folder is opened again: song 1 reads "replied", the reply on disk is unchanged, the route counted exactly one send for
song 1 across both runs, and the spend counted for song 1 equals the worst-case cell cost.

**Acceptance Scenarios**:

1. **Given** song 1's record says "sending", its reply and a matching receipt are on disk, **When** the folder is opened,
   **Then** a recovery note records song 1 as replied from disk with the reply's hash, the record file is left as written,
   one event is logged, and song 1 is not sent again.
2. **Given** the same folder, **When** the spend so far is read, **Then** song 1 still counts at the worst-case cell cost
   (unknown at bound), not at the receipt's reported usage.
3. **Given** the reply was a joined multi-turn reply, **When** recovered, **Then** the joined text's hash is checked too,
   and a reply whose turns could not be joined is recovered as "held" for a person, as it would have been without the crash.

---

### User Story 2 - A crash before any reply stays unknown at its bound (Priority: P1)

The runner wrote song 2's "sending" record and died before any reply. On reopening, song 2 is marked uncertain, its spend
counts at the worst-case cell cost, the recovery note says the spend is unknown at its bound, and nothing is resent; a
person decides with `factory rerun`.

**Why this priority**: the first crash point of the acceptance; it must not change.

**Independent Test**: a planted "sending" record with no reply: after reopening, song 2 is uncertain with the existing
code, the recovery note records "unknown at bound", and the route counted no new send.

**Acceptance Scenarios**:

1. **Given** a "sending" record with no reply and no receipt, **When** the folder is opened, **Then** song 2 is uncertain
   (`factory.runner_gone`), its spend counts at the worst case, and nothing is resent.

---

### User Story 3 - A stale or mismatched reply is never adopted (Priority: P1)

An attempt folder holds a reply and receipt that do not belong to this attempt: copied from an earlier run, from another
attempt or song, for another request, or a reply whose bytes no longer match the receipt. On reopening, the system refuses
to adopt it, names the reason, and treats the song exactly as in User Story 2 (uncertain, unknown at bound, no resend).

**Why this priority**: the planted fault of the acceptance ("stale prior-run output").

**Independent Test**: six planted folders (other run, other song, other attempt, other request hash, reply bytes changed,
other route) each end uncertain with the named reason and no send.

**Acceptance Scenarios**:

1. **Given** a receipt naming another run, **When** the folder is opened, **Then** the song is uncertain with the reason
   `run_id` and its reply is not adopted.
2. **Given** a receipt whose reply hash differs from the saved reply, **When** opened, **Then** the reason is `reply_hash`.
3. **Given** a record from before this feature (no receipt), **When** opened, **Then** the old route holds: uncertain,
   as today, with no reason added.

### Edge Cases

- A receipt that cannot be read or has another schema: not adopted (reason `receipt_unreadable`).
- A reply on disk without a receipt (a crash between the two saves): not adopted; uncertain as today.
- A receipt but no reply file: not adopted (reason `reply_hash`).
- A second opening after a recovery: the recovery note already exists, so nothing changes and no second event is logged.
- A live runner still sending the song: the folder is not recovered while the runner holds the folder (existing rule).
- A failed or refused reply: no receipt is written (only valid replies get one), so a crash there leaves the song uncertain.
- Mock routes: a recovered mock reply keeps its mock label; it never counts as a real model.
- `factory rerun --cell N` on a recovered song follows today's rerun rule (a new attempt, sent only on a person's
  command); this feature does not change rerun.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a valid reply (one the runner classes as ok: not failed, refused, malformed or empty) is saved (and, for a multi-turn reply, after its joined text is saved or found
  unresolved), the runner MUST write a reply receipt in the attempt folder before it rewrites the record; the receipt
  names the run, song, attempt, request hash, reply hash, joined-text hash when there is one, the outcome it would record
  (replied or held), the route actually used and whether it was a mock, the served model and the reported usage, and never the prompt text, the reply text or a credential.
- **FR-002**: When a folder is opened and an attempt's record still says "sending" with no recovery note, the system MUST
  adopt the saved reply only when all of these hold: the receipt is readable with its schema; its run id equals the
  record's run id (both absent counts as equal) and, when the folder has a run id file, that id too; its song and attempt match the folder; its request hash matches the record's; the saved
  reply's hash matches the receipt; the joined text's hash matches when the receipt names one; its route and mock flag
  match the record's.
- **FR-003**: An adopted reply MUST be recorded in a new recovery note (state replied or held, code
  `factory.recovered_from_disk`, the reply hash), with one `recovered` event, and the record file MUST be left as written.
- **FR-004**: A reply that fails any check of FR-002 MUST NOT be adopted; the recovery note keeps today's uncertain outcome
  (`factory.runner_gone`) and adds the first failed check as its reason (`receipt_unreadable`, `run_id`, `cell`,
  `attempt`, `request_hash`, `reply_hash`, `joined_hash`, `route`).
- **FR-005**: Every recovery note MUST state how the song's spend is booked: `unknown_at_bound` for every recovered attempt,
  because the record's budget was never settled; spend totals keep counting such an attempt at the worst-case cell cost.
- **FR-006**: Recovery MUST never send, resend or retry a request, switch route, provider or key, or change the record's
  reservation; the spend reservation is still written before the send (unchanged); a person reruns only with
  `factory rerun`.
- **FR-007**: Attempt folders without a receipt (written before this feature, or a crash between the reply and the
  receipt) MUST take today's route unchanged.
- **FR-008**: Tests use planted routes and planted folders only: zero outbound connections, no program started, no
  credential read; consent and caps behave as today.
- **FR-009**: Recovery MUST run where it runs today (when a runner opens the folder) and never while a live runner holds
  it; a recovered song MUST count as finished in the run's end report (replied, or held for a person), not as open.
- **FR-010**: The receipt MUST stay in the attempt folder after the record is rewritten; when it cannot be saved the
  runner MUST continue as today and log a `receipt_unsaved` event.

### Key Entities

- **Reply receipt**: one small file per attempt with a valid reply: run, song, attempt, request hash, reply hash, joined
  hash, outcome, route, mock flag, served model, reported usage, time written.
- **Recovery note** (existing, extended): state, class, code, time; now also the spend booking, the adopted reply hash or
  the reason a reply was refused.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the crash-after-reply drill, the song is recovered as replied with 0 extra sends and the reply bytes
  unchanged, in 100% of runs.
- **SC-002**: In the crash-before-reply drill, the song is uncertain, booked unknown at bound, with 0 extra sends.
- **SC-003**: All 6 planted mismatches (other run, song, attempt, request, reply bytes, route) are refused with their named
  reason and 0 sends; 0 correct receipts are refused.
- **SC-004**: Spend so far counts every recovered attempt at the worst-case cell cost (the same total before and after the
  recovery).

## Traceability

- "crash after durable dispatch before result" -> User Story 2, FR-005, FR-006, SC-002. "crash after valid output before
  checkpoint" -> User Story 1, FR-001..FR-003, SC-001. "book unknown at bound" -> FR-005, SC-004. "validate
  output/hash/identity" -> FR-002. "recover without replay" -> FR-003, FR-006. "Plant stale prior-run output" -> User
  Story 3, FR-004, SC-003. Old folders -> FR-007. Test boundary -> FR-008. Where recovery runs and how a recovered song
  counts -> FR-009, User Story 1. Receipt kept or unsaved -> FR-010, Edge Cases.

## Assumptions

- "Song workspace" is read as the place a paid batch keeps its songs (the factory run folder), the same reading as MG-1333;
  the workspace request journal has no reply-without-checkpoint moment (Background) and is unchanged.
- Smallest testable reading of "book unknown at bound": the song stays counted at the worst-case cell cost and the
  recovery note says so; settling the real cost later is a person's step and out of scope.
- The receipt's reported usage is kept for the person and later reconciliation only; it never settles the budget.
- Showing recovered songs differently in the studio window is not part of this feature (no GUI change is needed: the
  status table already shows the recovery note's state).
