# Contract: commit and Undo bench (MG-1295)

`Result<CommitUndoReport> measureCommitUndo(DocumentBridge& bridge, const std::function<Composition(const Composition&)>& edit,
const CommitUndoBudgets& budgets = {}, const CommitUndoStages& stages = {}, bool enforceTiming = true)`

1. before = bridge.score(); preview stage: edited = edit(before) (timed). Equal multiset -> error `bench.edit.unchanged`
   (no commit, no undo run).
2. commit stage: bridge.edit(edited, "bench move") (timed, release-to-commit). Error -> report.error = code, pass false.
3. undo stage: bridge.undo() (timed). Error -> report.error.
4. restoredByUndo = multiset(bridge.score()) == multiset(before); changedByEdit = multiset(edited) != multiset(before).
5. overBudget lists "preview", "release-to-commit", "undo" for stages over budget (only when enforceTiming).
6. pass = no error, changedByEdit, restoredByUndo, overBudget empty. text = "preview X ms; release-to-commit Y ms;
   undo Z ms; notes restored: yes|no; over budget: ...".
