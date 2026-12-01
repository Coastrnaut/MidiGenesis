# MG-366 Manual edit synchronization: research notes

Round 3 research note. Sources reused (no new source needed): S634 (git rebase: replay onto the new base, stop on
conflicts; registered for MG-365 and also informing MG-366) and S520 (optimistic offline lock: writes prepared against
an older version are rejected; MG-327). Both were read live on 2026-11-30 as read-only page fetches.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S634 | git-rebase documentation | DESCRIPTION | Replay onto a new base; stop for the user on conflicts. | After each manual gesture, replay disjoint candidates onto the new version and stage the rest; the person's edit is never lost. | Lock the song while roles work; last writer wins. | `test_edit_sync` gesturesReevaluatePendingWork. |
| S520 | Optimistic Offline Lock | Pattern description | A write prepared against an older version is rejected. | Stale approvals are refused by the workspace's compare-and-commit, so a late agent result cannot overwrite manual edits. | Re-applying stale results automatically. | `test_edit_sync` staleResultsCannotOverwriteManualEdits. |

Design notes: synchronization wraps the MG-327 document bridge without changing it; each edit, undo, redo or branch
switch that creates a new version runs one pass (MG-364 task labels, MG-365 candidate rebase or conflict). Passes never
approve, dispatch or move a branch and are idempotent per version.

Limitations: the session's task list and read sets are supplied by the caller until the MG-359/360 session service is
on main; no measured latency claim; no human evaluation.
