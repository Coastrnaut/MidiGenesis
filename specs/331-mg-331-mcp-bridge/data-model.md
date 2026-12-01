# Data model: MG-331 MCP bridge

No schema change. MCP candidates are revisions on draft branches (MG-329 storage).

| Entity | Fields | Rules |
|---|---|---|
| song.read result | branch, revision, revision_token, plan_state, summary {title, tracks [id, name, notes, locked], notes}, score (optional, canonical JSON text) | read only; no paths |
| song.propose arguments | base_revision (`^w1-[0-9]+-[0-9a-f]{64}$`), score (canonical score JSON as text, 2..1048576 bytes; the registry requires closed input objects), reason (1..500 chars) | closed schema (additionalProperties false); argument size bounded by MG-199 quotas |
| song.propose result | candidate_revision, candidate_hash, candidate_branch, base_revision, note | candidate authored `agent:assistant` on `assistant/c-<seq>[-n]` |
