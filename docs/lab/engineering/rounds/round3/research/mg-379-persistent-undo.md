# MG-379 Persistent undo: research notes

Round 3 research note (one file per feature). Source S654 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md; it was read live on 2026-11-30 as a read-only page fetch. S521 (QUndoStack, MG-327)
is reused for the redo rule. Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S654 | GNU Emacs Manual, Undo | undo, undo-only, undo-redo, undo limits | Undo commands become part of the undo record once another command breaks the sequence; undo-only and undo-redo give linear behaviour; records are bounded by size limits. | Undo that appends versions keeps every state recoverable; explicit linear stacks (new change clears redo) match what musicians expect from DAWs. Unlike Emacs, nothing is discarded by a size limit. | Emacs-only undo of undos (unfamiliar redo); moving the head back (rewrites history); replaying history on attach (cost grows, a window changes results). | `core.workspace_persistent_undo_standalone`; `test_workspace_versions` undoAfterReopen; `test_document_workspace` |
| S521 | Qt, QUndoStack (MG-327) | push(); Clean State | Pushing after an undo deletes the undone commands. | A new change clears redo. | Keep redo after a new change (branching undo; out of scope). | checkScriptedSequenceAndRestart step 9 |

## Design summary

- Undo and redo still append a version equal to their target (MG-327, no history rewriting, MG-377).
- The undo and redo stacks are persistent linked lists recorded with every version in its commit record (MG-378):
  stack tops after the version plus the node it pushed (`value`, `next`, `depth`). Any head's state is read with at
  most three record lookups, identical after a restart, and shared by every front end on the branch.
- Undo/redo through any path must restore exactly the current top (`ws.service.undo`); restore of any version stays a
  normal, undoable change. A branch starts with empty stacks at its fork point.

## Reconciliation with MG-327

MG-327 kept per-session undo lists (empty after reopening; refresh cleared them when another writer committed). That
model is replaced, not duplicated: the document bridge reads the durable state. The MG-327 tests were updated: a
reopened document can undo the last gesture, and after another writer's commit the refresh offers that commit as the
next undo step (undo still never jumps over it). The 200-entry cap is gone; depth is reported.

## Limitations

- Versions saved before this feature have no undo record, so undo history starts at the first version saved with it.
- No selective (region) undo and no undo tree UI; the studio's existing undo/redo actions and shortcuts are unchanged.
- Power-loss behaviour beyond the storage engine's documented assumptions is not claimed; restart is tested by
  reopening the store (in memory) and a real SQLite file.
