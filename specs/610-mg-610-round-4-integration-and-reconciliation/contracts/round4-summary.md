# Contract: Round 4 reconciliation outputs

## `final_reconcile.py verify` (stdout additions when the ledger declares Round 4)

```text
round 4 summary MG-582..MG-611: passed <n> of <count>; open <id> (<state>), ...; result <complete|incomplete|fail>
round 4 owner checks: <k> owner-pending of 10 (<key>, ...); real sub-gates owner-pending <m>
```

The last line stays `final reconciliation: <complete|incomplete|fail>` (CTest `governance.final_reconcile` regex
unchanged). Exit codes unchanged: 0 unless an integrity error (1) or a missing input (2); `--require-complete` exits 1
while incomplete.

## Markdown report section

`## Round 4 summary (MG-582..MG-<last>)` with: a result line, an open-work table (Feature, Name, State), a real
sub-gate table (Feature, Scope, State, Note), an owner-check table (Check, Title, Ledger IDs, State, Source) and the
release hold sentence.

## `release_readiness.py`

An extra area row `Round 4 AI-first studio (MG-582..MG-<last>)` with key `round4` when the ledger declares Round 4;
the `governance.release_readiness` regex is unchanged.

## `handoff_check.py`

New error codes `H10` (Round 4 open work), `H11` (Round 4 owner actions and owner-check keys), `H12` (links: Round 3
handoff to Round 4 handoff; a checkpoint links the Round 4 handoff with the first resume command). Output `handoff: OK`
unchanged on success; self-test prints `handoff selftest: all <n> defects detected`.
