# Data model: MG-1246

- **X8 census table** (`tests/fixtures/x8_census/contour_wave_v1.tsv`): header comment lines (`#`, with the writing
  build and reason), then rows `preset<TAB>seed<TAB>smf_sha256`. One row per (preset, seed); 9 rows. A value never
  changes in place: a deliberate change writes `contour_wave_v2.tsv` with a reason.
- **Check finding**: `DEFECT <file>:<line> direct <name>( call; use mg::pmath::<name>`.
