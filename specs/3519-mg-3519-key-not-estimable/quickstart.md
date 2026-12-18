# Quickstart: MG-3519

```text
ctest -C Release -R "^(core\.key_not_estimable|core\.brief_adherence|cli\.r6_studio_adherence)$" --output-on-failure
midigenesis adherence drums.mid --prompt "a rock song in D minor at 100 bpm"   # key item: not run, cannot be estimated
```

## Evidence

2026-12-18, Windows Release (slot build of feat/mg-3525-3519-reader-key):

- core.key_not_estimable passes: empty, drums-only and even-chromatic songs give "cannot be estimated (...)" in the
  prompt key item, realised_key, shipped and the instrument key field (pass and margin null); the metric, the chart
  key and the findings key check say unknown or not estimable; a pitched song keeps "(estimated from notes ...)".
- Planted fault: with src/analysis/analysis.cpp restored to 25c2cb062 the check fails at the prompt key item
  ("not run: the key ..." expected).
- Product guards (`agent-ninja-product`): 2395/2395.
- Targeted run: 98/98 (adherence, findings, key estimate, chart analysis, lab attributes, MCP); core.findings updated
  for pass null on not_estimable.
- CLI: `midigenesis adherence drums.mid --prompt "... in D minor ..."` on a file with a C major key signature now gives
  "C major (declared; from the notes the key cannot be estimated (no pitched note sounds))" instead of
  "C major (estimated from notes C major)".
