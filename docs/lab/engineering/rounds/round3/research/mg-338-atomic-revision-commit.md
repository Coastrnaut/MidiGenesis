# MG-338 Atomic revision commit: research notes

Round 3 research note (one file per feature). New source S553 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md (read live on 2026-11-30, read-only page fetch). Reused: S459 (atomic commit), S376
(transactions, BEGIN IMMEDIATE), S551 and S552 (limits). Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S459 (reused) | SQLite atomic commit | Commit sequence | A transaction commits all its page changes atomically across tables. | Writing blobs, revision, parents, head, decision, proposal status and event in one transaction makes the approval all-or-nothing. | Decision written after the commit (rejected: crash window). | `core.workspace_atomic_standalone` |
| S376 (reused) | SQLite transactions | BEGIN IMMEDIATE | IMMEDIATE takes the write lock at BEGIN. | The compare-and-commit check and every write share one snapshot. | Deferred BEGIN (rejected: upgrade can fail as busy). | existing MG-322/MG-323 tests |
| S553 | How SQLite Is Tested | 3.2 I/O Error Testing; 3.3 Crash Testing | Fail the k-th operation for growing k until the operation completes; verify integrity and all-or-nothing. | The same sweep at statement level, judged by an independent reader, proves the commit protocol of this adapter. | Random faults; custom VFS (not reachable through Qt Sql). | `governance.workspace_fault_oracle` |

## Observed result (this host, 2026-11-30)

The approval commit (attached MGL plan, approve decision, proposal approval) executes 25 statements after BEGIN
IMMEDIATE, the last being COMMIT. The fault matrix ran 50 faults (25 statements x before/after execution) on identical
deterministic workspaces; Python's sqlite3 3.49.1 classified 49 files as exactly the pre-commit state and 1 as exactly
the post-commit state (the after-execution fault at COMMIT: the commit reached the file and the caller was told it
failed); 0 partial states; integrity and foreign-key checks passed on all 52 files.

## Limits

Statement-level faults inside one process only. Not reproduced: SQLite's own VFS-level I/O faults inside a statement,
unsynced-write reordering, power loss. Process kill is MG-339. The after-COMMIT case is intentionally conservative
(reported failed although durable); recovery re-reads the head.
