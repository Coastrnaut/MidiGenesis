# Data model: MG-4643

Nothing stored changes. Read:

- **Audit row** (`provider_audit`): `seq` (number), `chain_hash` (empty for rows from before migration 0011), `link_hash`.
- **Build record** (`events`, kind `provider.audit.build`): payload `audit_id` (the row's number) and `build`.

In memory:

- `AuditBuilds.byRow`: number -> build, one entry for each readable record.
- `AuditBuilds.repeated`: numbers that a second readable record names (new; counted in `damaged` before).
- `AuditBuilds.damaged`: records that can't be read; no witness.
- `AuditChainReport.status`: `empty`, `intact`, `unchecked` (new), `incomplete` (new, build records unreadable) or `broken`; `reason` gains `row_missing`.

| Row there | Chain value | Build record | Result |
|---|---|---|---|
| yes | valid | one or none | chained |
| yes | none | one | broken, `chain_missing` |
| yes | none | none, before the first chained row | unchained, no problem |
| yes | none | none, after a chained row | broken, `chain_missing` (as before) |
| yes | any | two | broken, `row_missing` |
| no | - | one or more | broken, `row_missing` |
| no | - | none | no problem (deleted on purpose, or a gap) |
