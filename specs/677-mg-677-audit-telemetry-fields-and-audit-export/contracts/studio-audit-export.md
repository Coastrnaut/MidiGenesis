# Contract: `studio audit export` (mg.studio.cli/1)

```text
midigenesis_studio_core studio audit export <AUDIT> --out FILE [--overwrite] [--dry-run] [--json] [--params '{"prices":[...]}']
midigenesis_ws studio audit export <AUDIT> --out FILE ...        (song options optional)
request form: {"command":"audit export","params":{"audit":"<AUDIT>","out":"FILE","prices":[...]}}
```

AUDIT: raw session audit JSON (`format` = `midigenesis.session-audit`) or an `MGAUDIT1 plain <sha256>` file.

Result (`ok: true`, exit 0): `{"outcome":"exported","records":N,"overflow":K,"calls":[...],"summary":[...],
"output":{"format":"jsonl","bytes":B,"sha256":H,"written":true|false}}`; `revision` and `content_hash` null when no
song option was given. Call and summary objects: data-model.md (without the `line` key).

| Case | Error code | Exit |
|---|---|---|
| no AUDIT | studio.usage.audit | 2 |
| no --out (parameter schema, MG-684) | studio.usage.params | 2 |
| invalid prices (schema; studio.usage.prices for what the schema cannot express) | studio.usage.params | 2 |
| AUDIT missing/unreadable/over 64 MiB | studio.io.audit | 3 |
| AUDIT DPAPI-encrypted | studio.io.audit_encrypted | 3 |
| output folder missing / write failed | studio.io.output | 3 |
| bad plain header hash, invalid JSON, not an audit | studio.parse.audit | 4 |
| output exists without --overwrite | studio.output.exists | 7 |
