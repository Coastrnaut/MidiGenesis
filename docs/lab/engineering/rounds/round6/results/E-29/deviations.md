# Deviations E29

- E29 method note: O (best-of-12) is realised as 12 `studio auto run --arm single` runs at seeds s..s+11 in seed order, the realisations, check and lexicographic selection of the best-of-n arm, because only single runs write each realisation's checks to the decision log; `studio auto log` is read besides `auto run` and `auto curve`.
- E29 deviation: the 48 failed-constraint cases (former E21) are the brief x seed cells whose single-pass realisation fails exactly one note-level check, taken from the E29 traces in frozen order, not the R6-037 scripted case set (`studio auto run` takes no located constraint); a repair round r is evaluation r + 1.
- E29 method note: the stop-rule iteration is one evaluation of the 24-evaluation L trace.
- E29 method note: the head of each run's draft branch is exported with `studio export --format mid` only to keep the song for listening (runner song rule); the export is never read by the analysis.
- E29 method note: the runner manifest takes no per-entry block, so the seam ids read by L/R/G are listed in objective-seam-ids.json beside result.json and in result.json `secondary.guards`.

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E29 sha256 3a60bc9f0ae8c756741c2d6dc92eb3fe2f0980c4d759dfbdcbbeea6c19980893 is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-12T08:41:08Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
