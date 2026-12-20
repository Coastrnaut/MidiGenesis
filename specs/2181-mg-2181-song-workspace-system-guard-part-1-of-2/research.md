# Research (MG-2181)

- Decision: origin session in the existing checkpoints.session_id column. Rationale: column and index exist since schema
  0001; no migration. Alternative: a draft-bundle key (rejected: drafts are user content, not provenance).
- Decision: four origin classes. Rationale: each needs a different sentence; "missing session" catches a deleted or
  foreign session record. Alternative: verified/unverified only (rejected: the person cannot tell why).
- Decision: clashes between jobs only, from the merged song, minus base clashes (keyed by part names, pitches, tick).
  Rationale: the acceptance is about merges of parallel roles; the existing MG-1471 classifier is reused unchanged.
  Alternative: block the merge (rejected: report-only keeps MG-373 behaviour and digests).
- Decision: power loss simulated by copying the files on disk after each acknowledgement (database + -wal); failed flush
  by the MG-338 statement hook refusing COMMIT. Rationale: process-level, deterministic, no hardware claim. Alternative:
  killing a child process (heavier; MG-558 already covers kills).
- Decision: write cache trust is the MG-337 durability class (synchronous FULL or EXTRA); the check asserts the durable
  class and synchronous >= 2 on the store under test. Rationale: refusal of weaker settings is MG-337's tested contract.
