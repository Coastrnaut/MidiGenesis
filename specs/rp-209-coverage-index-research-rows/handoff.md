# RP-209 handoff to the lead (the lead writes the index and the check; research edits neither)

Written 2026-12-10 ~21:15 EST from `docs/lab/research-review-audit/rp-209/record.md`.

| Id | Ask | Why |
|---|---|---|
| H1 | Merge `docs/lab/research-review-audit/rp-209/research-rows-delta.tsv` (sha256 e25dac8e...) into `coverage-index.tsv` by source id: replace REG:L-07, R19-37, RP-031; add RP-188..RP-238 and the 50 RT: rows | FR-002, FR-003 |
| H2 | Add the RT: family to `tests/governance/coverage_index.cmake` and set `ROWS=424 R19=40 REG=102 RP=232 RT=50` in the same commit as the index; run `governance.coverage_index_counts` and send the result | SC-006; record §3 |
| H3 | Copy research's 19 residual dispositions (record §4: 16 agree, 3 amend) beside your residual rows before the allocation window opens | FR-006, FR-010 |
| H4 | Add your 139 lead-family entries (64 + 10 + 26 + 7 + 32) so the 281 primary total can be checked; until then the steer §7 count is open | record §3, O1 |
| H5 | Optional: regenerate the other 180 RP rows' evidence sha (7748d0451 → current ledger commit) with the same rule | record §2 |
