# Data model: CLI and MCP promote and merge (MG-654)

No new stored entity. Reported structures:

## Preview report (`mg.ws.merge/1`)
- `operation`: merge | promote
- `applied`: bool (false for a preview or a refusal)
- `target`: {branch, branch_id, token, revision}
- `incoming_revision`, `ancestor_revision`
- `candidate`: {revision, hash, author} (promote only)
- `taken`: ["<kind>:<identity>", ...] sorted
- `conflicts`: [{kind, identity, reason}] sorted (reason: both_changed | delete_modify | add_add | locked |
  plan_not_merged | missing_track)
- `renumbered`: [{from, to}]
- `result` (applied only): {revision, token, sequence, envelope_hash, score_hash}

## Stored version (existing)
Kind merge, first parent = previous target head, second parent = incoming or candidate version, decision merge or
promote, author user, reason = the label.

## Merge grant (MCP host, in memory)
`songMergeTarget`: branch name given at launch; absent = tools not registered and `project.mutate` not granted.

Validation: `--into`/`into` required; `--base`/`base_revision` required when applying; token pattern
`^w1-[0-9]+-[0-9a-f]{64}$`; hash pattern `^[0-9a-f]{64}$`.
