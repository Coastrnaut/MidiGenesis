# Deviations E57

- E57 method note: the entry cites the loader at scripts/r6/corpus/loader.py; the same R6-220 loader now lives at scripts/experiments/corpus.py (folder renamed 2026-12-05).
- E57 method note: the entry names `studio reproduce` for re-realisation; it writes no file, so the scored realisation comes from `studio snapshot` (equal SMF sha256); reproduce is the compile check of the random plans.
- E57 method note: the realised key, tempo and metre are read once per realisation with `studio adherence` and judged against the sidecar with the R6-007 tolerances outside the call, so one realisation is judged against its own, a deranged and every prompt's attributes.
- E57 method note: the R6-166 grammar export holds productions and example sentences, not a generator; random plans are drawn statement by statement (TEMPO, KEY, METER, SECTION values and the export's example harmony sentences).

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E57 sha256 c75912caa8b034fe5da8d568b44cd2d93767028ceb5bef944867209751f74a0d is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-10T17:41:06Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
