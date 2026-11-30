# Research: MG-137 Baseline evidence reconciliation

## Reference for historical records
- **Decision**: committed frozen digest (SHA-256 of canonical JSON per record) generated from snapshot 6de8bf2, plus optional field-by-field comparison with `git show 6de8bf2:.autonomy/ledger.json`.
- **Rationale**: works in shallow clones and CI; Git comparison adds precise field diffs when available.
- **Alternatives**: Git-only (fails in shallow clones); copying all 136 records (duplicates the ledger, larger diffs).

## Canonical form
- **Decision**: `json.dumps(record, sort_keys=True, ensure_ascii=False, separators=(",", ":"))` encoded UTF-8.
- **Rationale**: insensitive to key order/whitespace; sensitive to any value change.

## Evidence to verify
- **Decision**: every `checks[].log` with `log_sha256`, every `real_validation.evidence[]` with `sha256`, and the existence of every `evidence[]` manifest path.
- **Rationale**: these are exactly the items the ledger validator trusts for passes; manifests carry no separate hash in records, so existence + their own step hashes are verified.

## Superseded scope
- **Decision**: read from `ledger.round2.scope_note` and autocreator.md section 4: MG-069..075 and MG-128.
