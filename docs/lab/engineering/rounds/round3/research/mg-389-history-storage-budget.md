# MG-389 History storage budget: research notes

Round 3 research note (one file per feature). Sources S872 and S873 are registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md; each was read live on 2026-12-01 as a read-only page fetch. S652 (content addressing,
MG-377) also informs the deduplication measure. Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S872 | SQLite, VACUUM | 2 Description; 2.1 VACUUM INTO; 3 How VACUUM works | Deleted content leaves free pages for reuse; the file shrinks only after VACUUM; VACUUM INTO writes a compact copy. | Report freed content, never a smaller file; no automatic VACUUM. | VACUUM after each cleanup; claiming the file shrank. | `core.workspace_storage_budget_standalone`; `test_studio_storage` |
| S873 | Git, git-gc | DESCRIPTION; NOTES; gc.pruneExpire | Housekeeping keeps everything reachable from branches, tags, index and reflogs and prunes only unreachable objects, protecting recent ones by a grace period. | Offer only unreferenced assistant candidates, removed only on the person's confirmation of an exact preview. | Automatic expiry; hiding instead of removing. | eligibility reasons and exact preview checks |
| S652 | Pro Git 10.2 | Object Storage | Identical content is stored once under its content address. | Measure deduplication (referenced vs stored bytes) instead of rewriting anything. | Delta compression (format change). | report against the independent oracle |

## Design summary

- `measureStorage` (one snapshot): per-kind totals (kind recovered from the content hash), versions, referenced, stored
  and shared bytes, growth per version, candidates and candidate-only bytes, draft bytes.
- Budget: append-only `storage.budget` records, newest wins, default 2 GiB with a warning from 80%; levels ok /
  approaching / over are warnings only (status bar after opening, storage dialog).
- Cleanup: assistant candidates alone on their draft branch and referenced by nothing (versions, branches, decisions,
  names, checkpoints, kept content; the newest version keeps the sequence counter) are removable; rejected ones are
  marked. `previewCleanup` gives the exact plan and a SHA-256 confirmation code; `WorkspaceService::cleanupCandidates`
  recomputes it inside one write transaction, refuses a different code, removes branches, versions and unique content
  through three new storage operations (reachable only from the service; architecture rule extended) and appends a
  `history.cleanup` record; the revision graph check treats recorded removed sequences as removed, not missing.

## Limitations and follow-ups

- Stored payloads are not compressed: that changes the storage format of every content item and needs a migration and
  a verification design (reported to the lead as a decision).
- The report reads every stored content item; on very large histories opening the storage view takes longer.
- Removal cannot be undone; earlier backups may still contain removed candidates (stated in the confirmation).
