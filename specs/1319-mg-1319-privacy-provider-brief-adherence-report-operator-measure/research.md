# Research: MG-1319

## R1 Same rule, not a copy
Decision: price with `PersistentBudgetProvider::reservationFor`, the function the real send reserves with (MG-494), over
the request after `toolLoopRequest`. Alternative: `preflightEstimate` directly (rejected: it skips the binding's model
and label rules, so the two could drift).

## R2 Admission
The studio provider commands have a no-reserve admission rule (studio_provider.cpp:218, used by `budget check` and
`provider send --dry-run`), but it checks the session's limits only. `ProviderBudgetLedger::reserve` also refuses on the
role's budget and on an unknown cost under a cost limit. Decision: split the read-only part of `reserve` into
`ProviderBudgetLedger::check` and use that, so dry-run and real refusals agree. Rejected: reusing the CLI copy (a used-up
role budget would be shown as `would_admit`).

## R3 Observing zero dispatch
The mock provider script counts its replies; the ledger lists attempts by session. Decision: the test asserts mock calls
0 and ledger attempts unchanged after the dry run, then 1+ after the real run on a copy.

## R4 Planted fault
Plant P1 (test-only switch in the check, not in the product): the dry run is replaced by a real call whose first
reservation is reported as the price. The check then sees matching prices but a mock call count of 1 and a new ledger
attempt, and fails. Plant P2: dry-run price computed without tool definitions -> tokens differ -> fails.
