# Quickstart: Metric documentation cards (MG-733)

From the slot root, after the Release build (build token wrapper, `agent-ninja-release`):

```text
ctest --preset agent-ninja-release -R "^(core\.r6_metric_cards|cli\.r6_metric_cards_results|cli\.r6_studio_metric_card)$" --timeout 900
```

Expected: `r6_metric_cards_check: OK (124 cards ...)` and `r6_metric_cards_results: OK`.

Manual:

1. `midigenesis_ws studio metrics card pitch.range --json`: `results` all `untested`, no citation.
2. `midigenesis_ws studio metrics card --all --results tests/r6/metric_cards/results/cited.json --json` (from the repo
   root): the planted metric's fields cite the file, its sha256 and the entry hash.
3. `... --results tests/r6/metric_cards/results/no_entry_hash.json`: exit 5.
4. Regenerate the pages: `mg_core_tests r6_metric_cards_check --write <repo root>`.

Evidence: `.autonomy/evidence/MG-733/` (command, exit code, log sha256, revision).
