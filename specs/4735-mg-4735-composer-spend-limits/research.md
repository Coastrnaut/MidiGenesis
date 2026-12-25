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

**Decision**: `applySpendSafety` reads the parameters page itself; its third parameter goes. **Rationale**: this closes the gap for all five in
one place, and MG-4354 gives the function the same signature. **Alternative**: a third argument at each caller; the fault was one forgotten argument.

## R2. The count

**Decision**: take `SpendCount`, `BudgetedProvider::shareCount` and `ProviderChainOptions::spendCount` from MG-4354
(branch `feat/mg-4307-4409-4316-4354-batches`, e5fda00b90, not joined), without its live limits. **Rationale**: it already looks and reserves
under one lock, and equal text makes the later merge simple. **Alternatives**: `BudgetSession` (MG-4280) needs its `turn` held for the
whole use of a provider, so a composer run would block the flow for minutes, or each would start from a copy and spend the rest twice.

## R3. What is held for a request on its way

One request, the upper estimate of its input, its maximum output and the worst-case price: the numbers `preflightEstimate` already gives. An unknown price
is held as unknown, so a cost limit refuses the next one until the answer is known.

## R4. Resume and restart

The supplier of `src/gui/mainwindow.cpp` is asked for a new run and for "Resume interrupted run" alike, so one change covers both. The count is a member of the window: it
outlives runs and connections and ends with the window (spec, Clarifications).

## R5. Overlap

- MG-4287 introduced `sessionClaudeSpend_`; the shared count replaces it. Its tests must stay green unchanged.
- MG-4354 counts per page, `counts_` in `StudioAiConnection`. At its merge the song pages' entry must become the window's count.
- `fix/g19-ci-reds` changes `spendPeriod()`. Nothing here reads or changes it.
