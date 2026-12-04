# Quickstart: RP-170

1. `git fetch` is NOT run (no network); uses the local origin/main.
2. `python -I docs/lab/eng-support/tools/rp170_golden_churn.py --ref 6ddeb8b0e1f9e4240af4114debce01147f2188ce --out out/rp170/golden-churn.json` (the report's numbers)
3. Run again to `out/rp170/golden-churn-2.json` and compare: files must be byte-identical (FR-014).
4. Spot check: pick three `per_file` top entries, run `git log <ref> --full-history --no-merges --diff-filter=M --oneline -- <path> | wc -l` and compare to `repins`.
5. Read `docs/lab/eng-support/golden-churn.md`; confirm top-15 table, >=4 proposals, keep-exact list.
