# Deviations E02

- E02 method note: the entry names the segmentation script scripts/r6/e02/segment_notes.py; the folder is now scripts/experiments/ and the segmentation lives in scripts/experiments/e02/analysis.py (the round plan's file).
- E02 method note: the entry names `studio reproduce` for realisation; it prints the SMF hash but writes no file, so realisations come from `studio snapshot` with the same plan and seed; `studio reproduce` is the compile check.
- E02 method note: the entry names `studio analyze`; the registry metrics come from `studio metrics` (the same registry, mean over the arm's seeds).

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E02 sha256 92c294e4a4a315a945af0263a934d880081d0be526d8a8aaef236d8f3061bb28 is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-10T16:37:44Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
