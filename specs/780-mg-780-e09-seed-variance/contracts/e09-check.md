# Contract: E09 check

- Inputs: tests/fixtures/r6/main/songs/main-01..24.mgl (fixture manifest hash pinned by the runner).
- Studio calls: `lab rank --pool DIR --ranker composite --compile-seed S` (20 calls); `metrics --input FILE --seeds S`
  (480 calls). JSON envelopes mg.studio.cli/1.
- Outcome rule: every composite cell observed and ICC defined -> support (ICC >= 0.5) or contrary (ICC < 0.5); else
  not_estimable with coverage. No p, no family; primary.mde = "not_applicable: check ...".
- Outputs: result.json/result.md (runner), per-metric.json, attempts.jsonl.
