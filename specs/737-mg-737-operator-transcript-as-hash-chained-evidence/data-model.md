# Data model: transcript `mg.r6.operator.transcript/1`

One canonical JSON object per line (sorted keys, separators `,` `:`), file `<sessions>/<session>/transcript.jsonl`;
`chain-head.txt` beside it holds the last record's `sha256` (64 hex, no newline).

Common to every record: `kind` (header | child | rejected | verdict), `seq` (1-based line number), `prev_sha256`
(64 hex; 64 zeros for seq 1), `sha256` (64 hex of the canonical record without `sha256`).

| Kind | Fields |
|---|---|
| header | `schema` (const `mg.r6.operator.transcript/1`), `session` (session-name pattern), `wrapper_version`, `entry` (Exx or null), `plan_sha256` (hex or null), `operator_guide_sha256` (hex or null), `skills` (list of {`path`, `sha256`}), `build` (program -> {`version_sha256`, `source_commit`, `build_type`, `compiler`, `preset`, `binary_sha256_info`}) |
| child | `verb`, `template` (enum of TEMPLATES), `argv` (anchored strings), `cwd` (anchored), `env_sha256`, `exit` (integer or null), `stdout_sha256`, `stdout_bytes`, `stderr_sha256`, `stderr_bytes`, `files` (list of {`path` relative, `sha256`, `bytes`}), `envelope_revision` (`rev_...` or null), `envelope_content_hash` (hex or null), `runner_result_sha256` (hex or null) |
| rejected | `verb` (verb enum or null), `code` (diagnostic code pattern `op.<area>.<name>`), `arg_index` (integer or null) |
| verdict | `verb`, `outcome` (OUTCOMES enum), `step` (null, `runner`, integer) |

Validation: `additionalProperties: false` on every kind; every string has `pattern`, `enum` or `const`; no free-text
field. Rules: seq increases by 1; first record is the only header; links and hashes as above.

Verifier result (stdout, not recorded): `outcome` verified | chain_broken | schema_invalid, `step` (record number or
null), `reason` (fixed code `op.chain.*` / `op.schema.*`), `records`, `head`.
