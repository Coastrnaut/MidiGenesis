# Data model: MG-389 History storage budget

No schema change.

- **StorageReport**: kinds (kind -> count, bytes), totalBytes, totalBlobs, versions, referencedBytes, storedVersionBytes,
  sharedBytes (= referenced - storedVersion), growth (sequence, revision, addedBytes), candidates, candidateOnlyBytes,
  draftBytes, transcriptBytes (blob kinds only; encrypted transcripts live in their own table and are reported by MG-492).
- **StorageBudget**: limitBytes (1 MiB..1 TiB, default 2 GiB), warnPercent (1..99, default 80), setBy, setAt; stored as
  append-only `storage.budget` events (subject = workspace id), newest wins.
- **BudgetLevel**: ok | approaching (total >= limit x percent / 100) | over (total > limit).
- **CleanupCandidate**: revision, branch id/name, role, hash, rejected (bool), eligible (bool), reasons (sorted list).
- **CleanupPlan**: revisions, branches, blob hashes (sorted), freedBytes, code (SHA-256 hex of the canonical JSON).
- **history.cleanup** event: subject = workspace id; payload {schema "mg.cleanup/1", actor, branches [{id,name}],
  revisions [{id, envelope_hash}], blobs, freed_bytes, code}.
