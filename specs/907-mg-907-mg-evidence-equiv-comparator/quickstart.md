# Quickstart: `mg_evidence equiv` (MG-907)

Build and run the tests (slot builds go through the build token):

```text
cmake --build --preset agent-ninja-release --target mg_evidence
ctest --preset agent-ninja-release -R "^(evidence\.r7_equiv_compare|evidence\.r7_equiv_refuses_registered)$"
```

Expected: 2 of 2 pass. The pass lines are `r7_equiv_compare: OK` and `r7_equiv_refuses_registered: OK`.

Manual checks on planted folders:

```text
mg_evidence equiv compare tests/evidence/equiv/pairs/identical/a tests/evidence/equiv/pairs/identical/b --json
mg_evidence equiv export --old-rev HEAD~1 --out <tmp>/old --path scripts/experiments/e02 --json
mg_evidence equiv report <tmp>/comparison.json
```

What to expect:

- compare: verdict `identical`, exit 0.
- export: export-manifest.json lists the e02 files with their sha256.
- report: the Markdown shows `<withheld>` for estimate, interval, p and outcome values.
- Any path under out/r6-holdout gives exit 7, `evidence.refused.holdout`, and nothing is read.
