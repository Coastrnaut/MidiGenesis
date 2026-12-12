# Deviations E41

- E41 method note: `studio validity metamorphic` takes no song and checks generated cases only, so the entry's song arm (24 R6-004 songs x 3 seeds) is not run; the census is 1,000 generated cases per metric-relation pair.
- E41 method note: engine, analyzer and export verdicts are the MG-715 suites' recorded tables (kept equal to the computed tables by CTest on the same commit), not a studio command run by this entry.
- E41 method note: the command has no identity relation; the identity baseline is the identity cases inside each run, and the negative control is the product's harness canary rather than a random pitch remap.
- E41 method note: the command also checks velocity scaling, which the entry does not list; its declared pairs enter the census like the others.

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E41 sha256 76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8 is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-12T09:13:23Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
