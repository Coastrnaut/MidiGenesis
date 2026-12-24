# Feature Specification: Studio sends journal their intent

**Feature Branch**: `spec/t1-privacy-b`

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4610 (lost work; decision 446, dialogue B; research R155 result-c row 4). Studio sends save only a provider-ledger
reservation; `RequestJournal::recordIntent` is reached only from lab commands, while docs/guides/ai-composer.md:501 says "Before a request
is sent: the request intent, its budget reservation and a journal entry, in one save". Acceptance from the ledger: a studio send through
the stand-in provider writes its request intent to the journal before the send; killed after the send, a restart shows it as uncertain
and does not resend it [planted: recordIntent skipped].

## Words

- **Studio send**: a request the studio window sends through its provider chain with the persistent budget layer (src/gui/mainwindow.cpp:258-263).
- **Task send**: a studio send made for a task of the song session (the table at ai-composer.md:497-512 starts with "You assign a task to
  a role and provider"). **Verb send**: an AI verb (Vary, Regenerate, Revise with AI) that runs without a session task.
- **Request intent**: a journal entry (MG-340) with the task, the SHA-256 of the exact request bytes (`IntentInput.requestDigest`,
  include/midigenesis/workspace/request_journal.h:91; here the audit's version-2 request hash of the request as the budget layer
  forwards it, include/midigenesis/ai/audit.h:97, so the intent and the audit row can be matched) and a link to the provider-ledger
  attempt that holds the money (`recordLinkedIntent`, src/workspace/provider_budget.cpp:922-935).
- **Uncertain**: dispatched with no recorded outcome; shown, charged at its reservation, never resent.

## Facts at the copy's commit (integ/rolling, read 2026-12-24)

- `PersistentBudgetProvider::send` (provider_budget.cpp:847-893) reserves a provider-ledger attempt and marks it dispatched before
  forwarding. It writes no journal entry and no request digest.
- `recordLinkedIntent` and the lab retry policy are the only callers of `recordIntent` (lab_commands.cpp:937).
- On reopen, the studio marks its own leftover dispatched attempts uncertain and resends nothing (src/gui/document.cpp:1625-1634, MG-833),
  and runs the journal's recovery (:1617-1619). So "uncertain, not resent" holds today for the money, but no request intent exists
  to show which request it was.
- No product code records a journal receipt or failure (`recordReceipt`, `recordFailure` are called only from tests and lab tools).

## Clarifications

### Session 2026-12-24

Lead decisions, reversible.

- Q: Fix the code or the guide? → A: The code for task sends (the guide's table is about them and the ledger's acceptance asks for it).
  For verb sends the guide row gets one sentence saying what each route keeps and that there is no journal entry (FR-006). The other way round (only fix the guide for both) is the owner's.
- Q: How is a task send closed? → A: A valid answer that is saved as a candidate records a journal receipt; an answer that fails, or
  fails validation, records a journal failure with its code and usage only (no answer text). Otherwise the attempt stays dispatched and
  becomes uncertain at the next open.
- Q: What does the person see after a crash? → A: The existing recovery list shows the request as uncertain, with its task and the time it
  was sent; nothing is resent (MG-341: a retry is the person's explicit new attempt).
- Q: Which studio paths are task sends? → A: Every studio path that sends to a provider for a session task, found at implement time;
  at the copy's commit that includes the variant job panel (src/gui/variant_generation_panel.cpp:287, `setTask`), and the
  "run assigned task" path has no caller (MG-4603). The implementer lists them in tasks.md T001 before writing code.
- Q: What if the intent cannot be saved? → A: Nothing is sent; new requests pause (`ws.journal.persistence`), as the guide says; the
  reservation is released.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A task send is saved before it leaves (Priority: P1)

**Why this priority**: the guide promises the request is saved first; for studio sends it is not, so a crash loses which request was sent.

**Independent Test**: a studio chain with the scripted stand-in provider and a workspace song with a task.

**Acceptance Scenarios**:

1. **Given** a task assigned to a role with the stand-in provider, **When** the studio sends, **Then** the journal holds the intent with
   the request digest and the linked provider attempt before the stand-in receives the request.
2. **Given** the intent cannot be saved, **When** the studio would send, **Then** nothing reaches the stand-in, the reservation is
   released and new requests pause with `ws.journal.persistence`.
3. **Given** the process is killed after the stand-in received the request, **When** the song is opened again, **Then** the request is
   shown as uncertain with its task, and the stand-in receives nothing more.
4. **Given** a valid answer saved as a candidate, **When** the song is reopened, **Then** the attempt is complete, not uncertain.
5. **Given** an answer that fails validation, **When** it is recorded, **Then** the journal keeps its code and usage and no answer text.

### User Story 2 - The guide says what a verb send keeps (Priority: P2)

**Acceptance Scenarios**:

1. **Given** ai-composer.md's "What is saved and when" table, **When** read, **Then** it says a verb send keeps, on the Claude API route, its
   budget reservation and dispatch mark, and on the Claude Code route its `calls.jsonl` line, and no journal entry.

### Edge Cases

- A send adopted from an earlier reservation (MG-494 `adoptReservation`): the intent is linked to that attempt, not a new one.
- A read-only song: no send records anything (the studio already refuses to record there).
- Two sends of the same task: two intents, never one reused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A task send MUST save its request intent, linked to its provider-ledger attempt, in one save before the request leaves.
- **FR-002**: A failed intent save MUST stop the send, release the reservation and pause new requests (`ws.journal.persistence`).
- **FR-003**: The send MUST be marked dispatched in the journal before it leaves (`beginDispatch`).
- **FR-004**: A valid saved answer MUST record a receipt; a failed or invalid answer MUST record a failure with code and usage only.
- **FR-005**: After a crash, an attempt left dispatched MUST be shown as uncertain and MUST NOT be resent.
- **FR-006**: Verb sends MUST stay as today, and the guide MUST say what they keep, per route: on the Claude API route the budget
  reservation and dispatch mark of the studio's spend safety (src/gui/ai_connection.cpp:349); on the Claude Code route one line in
  the song folder's `calls.jsonl` (src/qt/cli_studio_route.cpp:839; no provider-ledger reservation). T010 re-reads both before writing the sentence. (Reader T1R, 2026-12-24: the
  Clarification's one sentence for all verb sends did not hold for the Claude Code route.)
- **FR-008**: Every studio task send path (tasks.md T001 list, `VariantGenerationPanel` at src/gui/variant_generation_panel.cpp:287
  included) MUST set the journal binding; a test per path checks the intent exists before the stand-in is called.
- **FR-009**: The journal intent holds the request digest only, never request or answer text; nothing sent to an AI changes, nothing is
  resent and no route or provider is switched.
- **FR-007**: A test with the stand-in provider MUST cover FR-001..FR-005.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of task sends in the test have a journal intent saved before the stand-in sees the request (today 0%).
- **SC-002**: After a kill, 0 requests are resent and 100% are listed as uncertain.
- **SC-003**: Each planted fault turns red exactly the test named for it (tasks T011, T014) and no other test: intent skipped (T003);
  the binding left out of the variant job panel (its FR-008 path test); a failed intent save that still sends (T004); no receipt
  recorded, or answer text in a failure (T006); a resend on reopen (T005). Each CTest log is kept outside the repository
  (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4610-<plant>.log).

## Assumptions

- Size: this touches the budget layer, the studio's task send path and the candidate save; if the estimate passes 3 hours, the
  implementer splits FR-004 into a second id (cycle-time rule 7).
- The stand-in provider is the scripted mock; no real model is used.
- Nothing of MG-1171..1183 is touched (B10.5).
