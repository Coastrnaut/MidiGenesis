# Research: MG-833 spend safety

## R1 Where the limits are enforced
- Decision: the chain's in-memory budget layer (`BudgetedProvider`, MG-176) with the Provider Studio limits and prices,
  merged with derived limits by the stricter value of each dimension.
- Rationale: it already preflights worst-case cost from prices before sending and refuses unknown cost under a cost
  limit; the Provider Studio test request uses the same values (`budgetLimitsFor`, `priceTableFor`).
- Alternatives: durable ledger limits (rejected: an existing ledger period keeps its first limits, so a changed
  Provider Studio limit would meet a stale durable limit; no API updates them).

## R2 How spend reaches the Cost and tokens panel
- Decision: bind the factory's existing `persistent_budget` layer (MG-485) on both studio chains to the song's ledger.
- Rationale: the panel reads only the ledger (`costTokenView`, `budgetPeriods`); the layer reserves, marks dispatched
  and settles every attempt with reported usage and a cost estimate. No product code set it before (audit F5-05).
- Alternatives: a separate in-memory spend view (rejected: not durable, a second source of truth).

## R3 Thread of the ledger writes
- Decision: a Qt-free port that opens a new store connection from the document's worker store factory for each ledger
  call, serialised by a mutex.
- Rationale: the composer coordinator and the flow requests run on worker threads; the studio's comment says SQLite
  stores are thread-bound; the durable tool loop already opens per-thread connections from the same factory.
- Alternatives: `QueuedBudgetPort` over the writer queue (rejected: the writer queue exists only for durable WAL
  workspaces); `DirectBudgetPort` over the UI store (rejected: cross-thread use).

## R4 The record before sending for single-request role calls
- Decision: the ledger reservation + dispatch mark (committed before the inner send) is the write-ahead record; the
  role name travels on the request; recovery on attach marks open attempts uncertain.
- Rationale: identical guarantees to the RequestJournal intent for spend (record before send, refuse on save failure,
  uncertain after a crash), without needing a durable session task per dock session (the audit's alternative).
- Alternatives: a RequestJournal intent per role request (rejected: needs an orchestration session task for every
  composer dock run; out of proportion for this fix; the durable tool loop keeps its own journal unchanged).

## R5 Save failure pause
- Decision: refuse the composer start while `criticalPersistenceAvailable()` is false; ledger write failures refuse
  each send in the worker.
- Rationale: the save tracker is the studio's single signal of failing saves (RequestJournal uses the same rule).
