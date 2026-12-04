# MG-391 History integration: research notes

Round 3 research note (one file per feature). No new source: the gate exercises decisions already sourced for the
phase - S650..S657 (MG-377..MG-381), S730..S734 (MG-382..MG-386) and S870..S874 (MG-387..MG-390) - all registered in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

## Gate design

- `core.workspace_history_integration_standalone` (Qt-free, memory store): 200 seeds x 30 random steps over edits on main
  and alternatives, alternatives from observed versions, comparison, merge (conflicts kept current; remaining lock
  conflicts must refuse the commit), undo/redo, restore, assistant candidates (attacks on the locked note refused at save),
  acceptance of stored candidates (stale when main moved), promotion, staged promotion, explicit stale attempts (manual
  commit, merge, restore with an outdated bridge), lock-bypass edits, restart, naming and explicit cleanup. After every
  step: every observed version not explicitly removed loads with its original content hash; exactly the removed ones are
  gone; the graph check with content is clean; the locked note keeps pitch and lock; refusals leave the store unchanged;
  restarts reproduce heads, undo states, names and history.
- `core.workspace_history_integration_planted_loss`: the same runner deletes one version behind the service's back; the
  gate must detect it (sensitivity check of the invariants).
- `test_history_integration` (SQLite): every operation with a database reopen after each step, a stale approval prepared
  before a restart refused after a later change, a lock bypass refused after a restart, and an archive roundtrip with an
  equal history description and every version decoding.

## Limitations

- Automated evidence only; no human or listening study (not applicable by owner decision). Random operations cover the
  phase's public operations, not every possible interleaving; failures print seed and step for reproduction.
