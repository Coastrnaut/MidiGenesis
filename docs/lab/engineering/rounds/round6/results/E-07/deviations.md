# Deviations E07

- E07 pre-freeze deviation RP-169 U1: the MusicXML note F1 secondary is not measured. No MusicXML reader exists on main and Round 6 adds none; the MusicXML file is still exported in every package. Logged before the freeze.
- E07 method note: the entry names `studio reproduce` for compile, decompile, compile, but no studio command decompiles on this build; the decompile path is reported not_estimable and never decides the outcome.

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E07 sha256 79f8a9bcdb244cf50994b76673fa46ff25a92b0ec714c857e210e5d329d54c2c is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-10T18:35:28Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
