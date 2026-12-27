# Contract: folded review list and persistence equivalence (MG-2462)

## RequestJournal::reviewList(limit) -> ReviewList
- Read-only. Folds pending proposals by retry-chain root (data-model rules). Errors: ws.store.*.
## RequestJournal::availableProposals(limit)
- Returns `reviewList(limit).entries[*].proposal` (same type as before). With no retries it equals the old result.
## Folded proposals
- Stay pending and loadable by `proposal(id)`; never deleted or rejected by folding. Approving one by its id is
  still the person's explicit choice (audit path); the list never offers it.

## Tests
| Test | Program | Planted case |
|------|---------|--------------|
| backlog.r8_189.ac01 | mg_core_tests retry_fold_check | unfolded list |
| backlog.r8_189.ac02 | mg_qt_tests test_workspace_persistence_equivalence graceful_vs_killed | one ending only; removed pending proposal |
| backlog.r8_189.ac03 | mg_qt_tests test_workspace_persistence_equivalence independent_notes | changed note under the same head id |

Compared in ac02: head revision and token, note sequence, pending proposals, pending decisions, queued tasks. Not
compared: session status wording, events (MG-356 leaves events out for the same reason).
