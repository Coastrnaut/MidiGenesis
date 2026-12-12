# Deviations E31

- E31 deviation: R6-004 has no album-brief fixtures; the 24 album briefs are derived from the 24 R6-004 songs (album i = songs i..i+5, wrapping, in that order); the R6-104 prompt's 12 briefs are superseded by the entry's 24.
- E31 method note: B and C realise the songs with `studio album add-track` (independent offline realisation); A's songs live on `auto album` track branches without an album record, so A is measured from its own album checks.
- E31 limitation: the R6-004 songs declare no shared motif, palette or harmonic signature, so B's bible holds only the key set and tempo band and C's bible is the widest valid one; `album add-track` realises the same songs in both, so B vs C is reported with `b_c_by_construction` (a fixture limitation for research, not an effect).
- E31 method note: each realised song is exported with `studio export --format mid` only to keep it for listening.

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E31 sha256 ceabaae62953378e1e32555bdf5544555000259620484253369319365bf52d03 is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-10T14:43:04Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
