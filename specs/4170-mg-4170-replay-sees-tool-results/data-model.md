# Data model: MG-4170

- **AuditRecord.requestHashVersion** (int, JSON `request_hash_version`, always written): 2 for new records; 1 when the
  field is absent. Valid values: 1, 2; anything else refuses the audit (`audit.format`).
- **AuditRecord.requestHashV1** (string, JSON `request_hash_v1`, always written; empty when unknown): the version-1
  fingerprint of the same request, kept beside a version-2 value so a replay can name the cause of a divergence
  (FR-008). Audits written before it have none.
- **Fingerprint version 1**: sha256 of {max_tokens, model, schema_hash, system, turns:[{role,text}], optional reasoning,
  grammar_sha256, cache_prefix} (unchanged).
- **Fingerprint version 2**: version 1 where each turn object also has, only when non-empty, `tool_calls`
  [{id, input, name}] and `tool_results` [{content, error, for}]. Content blocks are never included.
- The audit format number stays 2.
