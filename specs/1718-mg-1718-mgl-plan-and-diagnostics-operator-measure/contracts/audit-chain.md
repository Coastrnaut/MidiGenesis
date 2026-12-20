# Contract: provider-audit chain and `midigenesis_ws validate` (MG-1718)

## Hash forms (SHA-256, lowercase hex, UTF-8 text, LF)

Chain text, fields in this order: attempt_id, session_label, role, provider_profile, provider_name, provider_kind, mock
(0/1), model, request_id, schema_hash, request_hash, response_hash, tools (names joined by `,`), stop_reason, outcome
(completed/failed/refused), failure_kind, failure_code, http_status, usage_known (0/1), input_tokens, output_tokens,
created_at (the stored 24-character UTC text).

```
mg.audit.chain/1
prev:<previous chain value, or 64 zeros for the first chained row>
<field>=<byte length>:<value>     (one line per field; a null is <field>=-)
```

Link text: `mg.audit.link/1`, `chain:<chain value>`, then result_hash, candidate_id, revision_id, linked_at in the same
field form.

## validate

Text output adds one line after the branch/version line:
- `audit chain: empty`
- `audit chain: intact, N chained rows, M unchained rows`
- `audit chain: broken at row S (<reason>)`
- `audit chain: unreadable` (the audit rows could not be read; the read error is listed as a problem)

A broken chain adds the problem `audit_chain_broken: provider audit row S: <reason>` and validate exits with the
validation code (as for any problem). `--json` adds:

```json
"auditChain": {"status": "intact", "chained": 3, "unchained": 0}
"auditChain": {"status": "broken", "chained": 3, "unchained": 0, "brokenAt": 2, "reason": "chain_mismatch"}
```

Validate never writes the workspace.
