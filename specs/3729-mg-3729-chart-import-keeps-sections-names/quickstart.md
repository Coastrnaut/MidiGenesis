# Quickstart: MG-3729

1. Build `mg_core_tests` and `midigenesis` (build token, `--target`).
2. `ctest --preset agent-ninja-release -R "^(core\.chart_import|cli\.chart_import)$"`.
3. Planted cases: 3 and 10 markers -> same SECTIONs; title kept; no_title; track names on exported tracks; end of
   track after the last note -> no extra bar, no "no notes start in bar" remark; signature on the last bar line.
4. Real songs (Music/research, not committed): funk 001 has 10 SECTIONs and its title; t06 exports with no bar warning.
