# Data model: MG-1163

## Table file `tests/test-audit.tsv`

Header lines (each starts with `# `): `# schema: mg.test_audit/1`, `# signoff_required: no|yes`,
`# signers: <who may sign, lead's rule>`. Then one column header line and rows sorted by audit id.

| Column | Kind | Rule |
|---|---|---|
| audit_id | id | `AUDIT-NNNNN`, unique, never reused |
| test | fact | census `name` |
| config | fact | census `config` |
| platform | fact | census `platform` |
| registration | fact | census `registration` (file:line) |
| properties | fact | `labels=..;run_serial=..;timeout=..;resource_lock=..;processors=..;disabled=..` |
| wall_s | fact | census `timing_s` or `unknown` |
| cpu_s | fact | `unknown` unless census `timing_kind` is `cpu` |
| fingerprint | fact | census `fingerprint` |
| needs_review | fact | census `needs_review` |
| status | fact | `in census` or `not in census` |
| assertions | review | free text, required |
| consumers | review | free text or `dispositions.json` for governance rows, required |
| mutation_group | review | test name or `none` or `dispositions.json`, required |
| disposition | review | `keep`, `fast`, `extended`, `release`, `retire-candidate`, `unknown` |
| signoff | review | `<reviewer> <YYYY-MM-DD>` |

Key: (test, config), unique. Generation writes fact columns only.

## Check outcomes

missing pair, duplicate pair, duplicate id, empty required review column (only when `signoff_required: yes` for
assertions/consumers/mutation_group/disposition; structural columns always), bad disposition value, bad sign-off form,
unsigned row (only with `yes`), tier entry naming an unknown id, governance row without a dispositions.json row.
