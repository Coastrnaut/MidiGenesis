# Contract: capability-catalog

```
mg_repo_check capability-catalog --census FILE [--census FILE ...] --taxonomy TSV [--critical FILE]
                                 [--removals FILE] [--known-flaky FILE] [--previous CATALOG] --out DIR
mg_repo_check capability-catalog --self-test  -> "capability-catalog self-test: OK (<n> cases)"
```
Writes DIR/catalog.tsv and DIR/summary.txt. Final stdout line `capability catalog: OK rows=N unmapped=U` or
`capability catalog: DEFECTS n` with DEFECT lines (`removal blocked`, `unknown removal`, `critical test dropped`).
Exit 0/1/2. CTest: `governance.r8_capability_catalog_selftest`, `governance.r8_capability_catalog`.
