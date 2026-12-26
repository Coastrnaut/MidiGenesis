# Data model: MG-4362

- Critique record: `spoke` (bool, new).
- Audit record (new records only): `settings` {max_tokens, reasoning (may be absent), grammar_sha256 (may be absent), cache_prefix (bool)}.
- Factory event line: unchanged bytes; new error code `factory.record_not_durable`.
