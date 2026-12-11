# Research input copies for MG-1149 (NE5' Q10)

Byte copies of research input files (RP-198), not Spec Kit files and not ledger edges. The test
`ne5.lineage_receipts` checks both copies against the sha256 values below before anything else runs.

| File | Source path on research/paper | Commit | sha256 |
|---|---|---|---|
| q10-rule-v2.md | docs/lab/research-review-audit/agents-1210b/q9-q11/q10-rule-v2.md | 430ab711d | 01ad3410ab8058f9ff618e9e42df12848422c3bb3e2080fc192f0a021609cdf3 |
| q10-cases-v2.md | docs/lab/research-review-audit/agents-1210b/q9-q11/q10-cases-v2.md | 430ab711d | fdf8cb3a5a8de0cf87eca7506318e5df2fbd14e90db223363e20ce2da8107263 |

The folder is checked out byte for byte (`-text` in .gitattributes), so the hashes hold on every platform.
