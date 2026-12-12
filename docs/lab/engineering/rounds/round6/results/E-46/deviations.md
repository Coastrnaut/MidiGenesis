# Deviations E46

- E46 method note: the entry asks one `studio bench run` process invocation per cell; the bench has no cell selection, so each census times all 35 cells in one process invocation.
- E46 method note: the entry counts seven stages; the bench reports six per-cell stages (mgl_compile, analyze_all, critic, export_smf, export_musicxml, pipeline) plus engine timings, taken as the seventh.
- E46 method note: per-cell peak memory, the 160 bars x 8 tracks point, the default-metric-set vs --all ablation and the R6-004 realism points cannot be measured with `studio bench run` on this build (reported not_estimable).
- E46 method note: the entry's contrary paper branch is never reached: the registered analysis makes no threshold comparison; stages with a slope above 1.0 in both censuses are listed under slope_above_1.

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E46 sha256 4d83efef7191cf173b5f47f859ebd60df4c38e339799936569cbe622f86c013b is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-12T09:14:35Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
