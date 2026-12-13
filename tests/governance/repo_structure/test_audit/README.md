# MG-1163 planted test-audit cases (CTest governance.test_audit_complete)

What this is: planted cases for the test-audit check.
How to run it: nothing to run here; the test `governance.test_audit_complete` runs each case (run with `ctest --preset
windows-msvc-release`).

Each folder holds a planted census (`mg.test_census/1`, configurations `core` and `release`, tests governance.alpha,
ai.beta and core.gamma; its review columns hold `CENSUS-REVIEW-TEXT`, which must never reach a table, FR-011), an
optional `table.tsv`, `tiers.tsv` and `dispositions.json`, and `expected-out.txt` (the exact stdout). The driver
(tests/governance/repo_structure/test_audit.cmake) runs each case in a scratch copy; a `write` case also byte-compares the table
with `expected.tsv` and runs `--write` a second time, which must print `added=0 vanished=0` and leave the bytes equal.

| case | mode | exit |
|---|---|---|
| fresh | write | 0 |
| add-one | write | 0 |
| vanish-one | write | 0 |
| other-config | write | 0 |
| complete-signed | check | 0 |
| missing-pair | check | 1 |
| duplicate-pair | check | 1 |
| duplicate-id | check | 1 |
| empty-disposition-yes | check | 1 |
| unsigned-yes | check | 1 |
| unsigned-no | check | 0 |
| bad-disposition | check | 1 |
| bad-signoff | check | 1 |
| governance-row-without-dispositions-row | check | 1 |
| tier-unknown-id | check | 1 |
| slowest-order | slowest | 0 |
