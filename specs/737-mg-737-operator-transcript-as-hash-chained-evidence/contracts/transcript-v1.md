# Contract: operator transcript version 1 and `op verify`

- Writer: every verb that starts a child, refuses a request on an existing session, or ends with a verdict appends
  records as in data-model.md and rewrites chain-head.txt.
- `python -I scripts/experiments/studio.py op verify --session S [--sessions D] [--root R] [--chain] [--schema]`:
  exit 0 with `result.outcome`:
  - `verified` (`records`, `head`),
  - `chain_broken` (`step`, `reason` in op.chain.not_json | op.chain.empty | op.chain.malformed |
    op.chain.not_canonical | op.chain.record_hash | op.chain.prev_link | op.chain.head | op.chain.unchained),
  - `schema_invalid` (`step`, `reason` op.schema.<keyword>, `field`).
  Version 0 transcripts: without flags the MG-729 structure check; with `--chain` or `--schema` `chain_broken`
  `op.chain.unchained` at step 1.
- Redaction: any argument matching research.md R3 -> exit 5, `error.code` `op.validation.secret_like`, message names the
  argument position only; nothing started; when the session exists one `rejected` record with `arg_index`.
- Schema file: docs/lab/engineering/rounds/round6/operator/schema/transcript.schema.json (`$defs` per kind).
