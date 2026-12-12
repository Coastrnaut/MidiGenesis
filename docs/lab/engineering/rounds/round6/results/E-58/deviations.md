# Deviations E58

- E58 method note: causes (c) export version-1 re-encoding and (d) engine-version change cannot be tested through the studio CLI and the R6-220 loader on this build; they are reported not_estimable, so 'unexplained' means a mismatch whose plan uses none of the constructs of causes (a) and (b).
- E58 method note: the loader keeps the recorded midi_sha256 only (no recorded SMF), so the first differing event of a drift row is not_estimable.
- E58 method note: the entry cites the loader at scripts/r6/corpus/loader.py; the same R6-220 loader now lives at scripts/experiments/corpus.py (folder renamed 2026-12-05).

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E58 sha256 7e8132c4719d63fd41ad1f0639f4954f2f63ec2811d5e5ebe0258d8682aa5259 is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-10T18:32:34Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
