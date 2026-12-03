# MG-382 Branch switch: research notes

Round 3 research note (one file per feature). New source S730 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetch). S322 (Logic Pro project alternatives)
was already registered for the section-3 table and is reused, not re-registered. Claims are
paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S730 | git-switch documentation | DESCRIPTION; OPTIONS (--merge, --discard-changes) | Switching moves the working state to the target branch so new commits go there; it is aborted when local changes would be lost unless the user explicitly merges or discards them. | Storing the pending edit on the leaving branch first (refusing the switch when that fails) keeps work from landing on the target branch. | Carry unsaved edits over (a merge); discard them. | `core.workspace_branch_switch_standalone`, `test_studio_branch_switch` |

## Design summary

A switch is view state of one studio window and writes no history record. `resolveSwitchTarget` reads the verified
head and MG-379 undo state of the target (unknown and archived branches refused). The studio stores the pending edit
on the leaving branch (refused switch on a failed save), checkpoints dirty drafts with the leaving branch, then follows
the target's head, undo stacks and drafts, carrying the selection by stable identity (MG-435 remap for ranges).
Every approval path records and checks the branch its work was prepared for (`requireOrigin`, `ws.bridge.branch`):
the revision token alone cannot tell two branches apart when their heads are the same version. The MG-366
synchronization runs only on the session's own branch. No migration: the origin lives in new candidate-record JSON
(written only when set) and in-memory values; older records stay "branch unknown" under the unchanged stale rule.

## Limits

Automated tests only (memory store and real SQLite files); no usability claim. The active branch is not remembered
across restart (opening starts on main). The MCP song.propose tool always targets main and reports its origin branch;
there is no studio approval surface for assistant candidates yet beyond the shared document path.
