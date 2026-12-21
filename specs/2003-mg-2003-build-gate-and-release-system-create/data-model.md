# Data model

| Item | Source | Rule |
|---|---|---|
| Stored content | `git ls-files -s` (blob id per path) | the reference |
| Checked-out file | `git checkout-index` with `core.autocrlf=true` | its raw blob id equals the stored one |
| Recorded hash | tests/governance/frozen/frozen-paths.tsv | equals the SHA-256 of the checked-out file |
