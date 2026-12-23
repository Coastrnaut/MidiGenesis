# Research: MG-2449

## R1 - How to know an answer crossed a restart

- **Decision**: the attempt state. `RequestJournal::recover()` (request_journal.cpp:285-312) marks every dispatched
  attempt without a candidate uncertain with an `attempt.uncertain` event. `recordReceipt` refuses non-dispatched
  attempts (`checkDispatched`, :54-65), so today a late answer can never be stored. A new explicit route accepts only
  uncertain attempts and stores `receipt_route = 'recovered'`.
- **Rationale**: no new open marker; the restart is already durable in the attempt state; the route is explicit and
  never called by recovery.
- **Alternatives**: a workspace-open event compared with dispatch time (new write on every open, clock-dependent);
  deriving "recovered" from `attempt.uncertain` events alone (an event scan per row, and the answer's route would still
  be unknown).

## R2 - Charge of a recovered answer

- **Decision**: the attempt becomes completed with the caller's usage; `countedMicros` (MG-340 data model) then counts
  known cost or, if unknown, the reservation; a linked ledger attempt keeps the ledger's own charge (the ledger row is
  already uncertain and stays charged at its reservation; the journal does not settle it).
- **Rationale**: never lowers a charge silently; the ledger stays the single accounting truth for linked attempts.
- **Alternatives**: settling the ledger row from the journal (crosses the MG-494 ownership rule).

## R3 - Where the allowance is computed

- **Decision**: `roleAllowance()` in cost_token_view.cpp, from the same `CapRow` arithmetic (`addCaps`, remaining =
  max(0, limit - settled - held)) that `costTokenView` uses.
- **Rationale**: one charge rule (MG-485 `attemptCharge`), so the allowance can never disagree with admission; the file
  is read-only by contract.
- **Alternatives**: a ledger method (writes live there; read-only views are kept apart by MG-463).

## R4 - Refusal reason in messages

- **Decision**: keep codes; add a reason clause to the message (`clamped by session: ...`, `journal limit: ...`), and
  CLI JSON adds `reason`. `admit()` already knows which budget refused (role first, then session).
- **Rationale**: callers that match codes (studio_provider.cpp:410-423, provider_budget.cpp:555) keep working.

## R5 - History order and edit lookup

- **Decision**: chains ordered by their first attempt's `createdAt` then id; within a chain oldest first by the
  `retry_of` link (bounded by `kMaxAttemptsLimit` = 10, refusing `ws.retry.chain` like `RetryPolicy::chain`). The edit
  fact reads `candidateForAttempt` -> proposals of that candidate -> the decision whose `proposal` matches from
  `decisions(10000)`; beyond that bound the edit reads `unknown`.
- **Rationale**: store.h offers no decision-by-proposal lookup; a bounded scan avoids a new store method; `unknown` is
  honest.
- **Alternatives**: a new store index method (more surface for both stores).

## R6 - Crash test slot

- **Decision**: a new slot `historyOrderAfterKill` in tests/workspace_qt/test_workspace_crash.cpp reusing
  `runAndKill` and `requestCount`; registered as `backlog.r8_176.ac04` running `mg_qt_tests test_workspace_crash
  historyOrderAfterKill` (QTest function filter) with the crash test's compile definitions and RUN_SERIAL.
- **Rationale**: the child program and kill points already exist; only the read-out is new.

## R7 - Mock flag

- **Decision**: mock when the linked ledger attempt's or the candidate provenance's profile id is a mock or replay
  profile (the same id test the cost view and MG-2529 use); unknown profile reads `mock: false` with `profile: unknown`.
