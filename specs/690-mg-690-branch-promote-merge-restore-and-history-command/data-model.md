# Data model: MG-690

No stored data changes. Entities are the workspace's existing records; the commands only read or append through the
service.

- **MergeActionRequest** (mg_core): operation (merge | promote), target branch (name or id, required), source (merge:
  branch, revision id or named version), candidate revision and hash (promote), apply (bool), base token (apply), label.
- **MergeActionOutcome**: staged report (absent when staging failed), error (refusal; nothing written), committed
  version (when applied).
- **Staged report JSON** (unchanged from R6-025, `mg.ws.merge/1` body): `operation`, `applied`, `target` {branch,
  branch_id, revision, token}, `incoming_revision`, `ancestor_revision`, `taken[]`, `conflicts[]` {kind, identity,
  reason}, `renumbered[]` {from, to}, `candidate` {revision, hash, author} (promote), `result` {revision, token,
  sequence, envelope_hash, score_hash} (applied).
- **Branch JSON**: id, name, kind (main | draft | alternative), head, forkedFrom, archived, createdAt (+ head_sequence in
  `branch list`).
- **Revision JSON** (`revision show`, `history list`): revision, sequence, branch, content_hash, score_hash, operation,
  author, parents, restore target, created_at.
- **History entry JSON** (`history search`): sequence, revision, branch, author_type, role, author, operation,
  provider {profile, model} | null, created_at, tracks[], sections[], decisions[], summary.

State transitions: merge/promote/restore append one version to the target branch (head moves forward); create adds one
branch record; every other command writes nothing. Refusals write nothing.
