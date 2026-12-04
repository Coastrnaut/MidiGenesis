# MG-386 Revision restore: research notes

Round 3 research note (one file per feature). New source S734 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetch); S322 (Logic Pro project alternatives
and backups) was already registered and is reused. Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S734 | git-revert documentation | DESCRIPTION; EXAMPLES | Reverting records new commits that reverse earlier ones, keeping the original history; resetting or restoring instead discard work or move the branch. | Restoring an earlier state as a new version keeps every intervening version restorable and makes the restore itself undoable. | Moving the head back (history rewrite). | `core.workspace_revision_restore_standalone`, `test_studio_restore` |

## Design summary

`restoreVersion(person, target, reason)` resolves the target (revision id of any branch, branch head or named version),
refuses equal content and appends one version of kind restore through `DocumentBridge::restoreTo`: the exact target
envelope, the restore target recorded (MG-378, content verified by the service) and a restore decision, in one
transaction. Nothing is removed or rewritten; undo returns to the pre-restore content. `previewRestore` shows the MG-383
summary first and writes nothing. The studio offers Edit > Restore version (list, confirmation with the summary,
restore).

## Limits

Whole-version restore only (partial restore is selective merge). Like undo, the target's lock state comes back.
