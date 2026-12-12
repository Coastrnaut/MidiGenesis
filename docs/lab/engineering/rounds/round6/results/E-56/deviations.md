# Deviations E56

- E56 method note: the entry cites the loader at scripts/r6/corpus/loader.py; the same R6-220 loader now lives at scripts/experiments/corpus.py (folder renamed 2026-12-05).
- E56 method note: the entry names `studio reproduce` for re-realisation; it prints the SMF hash but writes no file, so the scored realisation comes from `studio snapshot` with the same plan and seed (equal SMF sha256).
- E56 method note: no `studio lab` mode is called A4; the MG-281 refinement A4 recorded is `studio lab critique-loop --mode a1` (default budget; the recorded A4 budget is not in the cells).

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E56 sha256 b15a0d986f2479b4681a268d8272d3c0137b8934ad95110760df81fd4fd54680 is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-10T18:32:41Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
