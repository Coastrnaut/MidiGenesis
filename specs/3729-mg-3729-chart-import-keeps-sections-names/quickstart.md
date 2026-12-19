# Quickstart: MG-3729

1. Build `mg_core_tests` and `midigenesis` (build token, `--target`).
2. `ctest --preset agent-ninja-release -R "^(core\.chart_import|cli\.chart_import)$"`.
3. Planted cases: 3 and 10 markers -> same SECTIONs; 10 markers with a bass anticipation at every start -> SECTIONs
   equal the markers, notes_cross_section counted, note-exact; off-grid marker moved; two markers on one bar merged; title kept; no_title; track names on exported tracks; end of
   track after the last note -> no extra bar, no "no notes start in bar" remark; signature on the last bar line.
4. Real songs (Music/research, not committed, counts only): on all 8 test-drive songs SECTION (name, start bar)
   equals the source markers; t06 exports with no bar warning.
