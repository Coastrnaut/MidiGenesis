# Deviations E10

- method note: campaigns run through the legacy `midigenesis campaign --guard on|off` (MG-671, the only guard switch); random search is the same command with generations 0 (one batch of 24), start with population 1
- method note: request from the R6-004 sidecar (tempo, metre, key, sections) and the frozen genre-to-preset map (folk -> singer_songwriter, hiphop -> boom_bap, chamber -> classical, others by name); the preset's weight profile
- method note: the exploit event uses the adherence pass rate (the entry's primary metric); guard flags are reported per arm, not part of the event

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E10 sha256 9baaa7dc11fe9128dccc7cab460d31f33987b1b8b1e8f2d56f7e0b8b6e7169c0 is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-10T17:41:11Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
