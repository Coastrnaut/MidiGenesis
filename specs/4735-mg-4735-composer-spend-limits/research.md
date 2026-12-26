# Research: one limit and one count

Read at a29f9a7077. No outside source was needed; every fact below is a place in the code.

## R1. Who takes the studio's spend safety today

| Caller of `applySpendSafety` | Limits it gets today | Count |
|---|---|---|
| `src/gui/ai_connection.cpp` build(), "ai_song_flow", connection of the flow and the AI actions | Provider studio and parameters page | the connection's own; starts again when a price, a limit or the song changes |
| the same place, connection of the AI verbs (`StudioVerbApi`) | both | its own |
| `src/gui/mainwindow.cpp` composer session supplier, "composer_session" | Provider studio only | `sessionClaudeSpend_` / `sessionLocalSpend_` |
| `composeWithProvider`, "generate_compose" | Provider studio only (and the Models panel's request limit through its consent check) | `composeClaudeSpend_` |
| `composeWithLocalLlm`, "generate_compose" | Provider studio only | `composeLocalSpend_` |

Two more pages send without `applySpendSafety`, through `enterInSongRecord` only: Test connection (`src/gui/panels.cpp`, Provider studio only,
`testSpend_`) and the status check (`src/gui/provider_studio.cpp`, Provider studio only, `usedRequests_` and its neighbours). Batches of the Provider studio are sent by
`BatchSender`, which has a ledger of its own and shares the status check's totals.

**Decision**: `applySpendSafety` reads the parameters page itself; its third parameter goes. **Rationale**: this closes the gap for all five in
one place, and MG-4354 gives the function the same signature. **Alternative**: a third argument at each caller; the fault was one forgotten argument.

## R2. The count

**Decision**: take `SpendCount`, `BudgetedProvider::shareCount` and `ProviderChainOptions::spendCount` from MG-4354
(branch `feat/mg-4307-4409-4316-4354-batches`, e5fda00b90, not joined), without its live limits, and set the count in `enterInSongRecord`.
**Rationale**: it looks and holds under one lock, and `enterInSongRecord` is the one step that every paid page passes. **Alternatives**:

- `ProviderBudgetLedger::reserve` with a shared limit (research's proposal). It also checks and books in one step, but its place is the song: there may be no
  song, the song may be read-only, and after opening another song the record is another one, so the limit would start anew. It stays the evidence.
- `BudgetSession` (MG-4280) needs its `turn` held for the whole use of a provider, so a composer run would block the other pages for minutes, or each
  would start from a copy and spend the rest twice. It is removed; Generate > Compose keeps only the turn, so that a second plan waits.

## R3. What is held for a request on its way

One request, the upper estimate of its input, its maximum output and their price: the numbers `preflightEstimate` already gives. It is an estimate: a provider that counts more
input than estimated can charge more. An unknown price is held as unknown, so a cost limit refuses the next request until the window is closed.
An HTTP error (400 or higher) without a report of use is booked as one request with no tokens and no cost, as before; a broken connection is booked at the estimate.

## R4. Resume, restart, windows

The supplier of `src/gui/mainwindow.cpp` is asked for a new run and for "Resume interrupted run" alike. The count is a member of the window: it
outlives runs and connections and ends with the window (spec, Clarifications).

## R5. Batches

**Decision**: `SpendCount::holdBatch` looks and holds a batch's estimate in one step before `BatchSender::send`; `setBatches` puts what became of it in its place.
**Rationale**: `BatchSender` keeps records that outlive the window and must keep its own ledger. **Alternative**: only read the count before a batch. Then other pages
would not see an open batch, and two sends could pass on the same rest. An offer that a limit refuses
uses the same sentence: `decideBatchRoute` takes it from `limitReachedText` when the limits name their page, and keeps its own words otherwise.

**One place decides**: `holdBatch`. `BatchSender::send` looks at the limit again, because it needs the person's opt-in, consent and allowance at that moment. It gets what all
pages used without any batch that is held or open, and adds the open batches itself, so each batch is in its sum once. It can therefore never refuse what `holdBatch` let
through, apart from those other reasons.

## R6. The sentence and the offline roles

The run's log had only the code ("provider failed: limit_exceeded (budget.requests)"), the flow did not pass budget messages on, and Generate > Compose always
named the Provider studio. **Decision**: `limitReachedText` in the budget layer; `studioChainLimits` fills in the page that set each limit. Limits without a page (command line)
keep their old text. The role's text also goes into its outcome, from which the session's text counts the offline roles (ruling 282). **Alternative**: a text per page;
six places would drift apart.

The offline roles are kept in the composer session's record, and the changes they made carry a mark (outside judgement J4735b). A sentence in the status line alone is lost with the next
status. The Models panel's limit is checked by the consent gate (`consent.max_requests`), so the role runner takes that code too.
The limit's sentence travels with each change from the coordinator (`SessionProposal::limitText`), because a run with a provider stores every role's changes before the next request (MG-4103). A
record written during the run then has the reason and the mark, and a program that is killed loses neither. Asking the coordinator for its outcomes at that moment was rejected: the run's own
thread is still writing them.
The text for a billable model without a price is shortened, because the session's log keeps 300 bytes of a line and cut off "nothing was sent".

## R7. Overlap

- MG-4287 introduced the composer session's own count, MG-4280 that of Generate > Compose; the window's count replaces both. Their tests must stay green unchanged.
- MG-4354: the decisions are in the spec's table "When MG-4354 joins".
- `fix/g19-ci-reds` changes `spendPeriod()` (e7744f2e45, merged here with 34a0820e4a). Nothing here changes it.

## R8. `ProviderBudgetLedger::renewSession` (MG-494)

It lets a person open a new budget period in a song's record, with limits of its own. The studio never calls it. **Decision**: this feature does not call it either.
**Rationale**: the limits are not in the song's record (R2), and the studio opens a new period by itself for every window, without limits. A renewal there would change
nothing that stops a request. What a person could want is a button "start a new count" for the window. That is a new word and a new way past a limit, so it is a feature
of its own and the owner's to ask for; it would replace the window's count and not use this function. **Alternative**: remove the function. It is the contract of a passed
feature with its own tests, so that needs a feature too. It stays, is named in the report as not used by the studio, and the guide no longer promises an "explicit renewal".

## R9. A parameters page that cannot be read

`parameterLimits` returned "no limit" when the stored values could not be read. **Decision**: if anything is stored for the way and cannot be read, the limits carry the
reason and every paid request is refused, as MG-4379 does for the Provider studio's limits. Nothing stored still means no limit from this page. **Alternative**: take the
automatic limits of the model; the person's own smaller limit would then be passed without a word.
