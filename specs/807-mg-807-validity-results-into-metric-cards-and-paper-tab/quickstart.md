# Quickstart (MG-807)

1. Build the Release tree (studio CLI) through the build token.
2. `python -I scripts/experiments/evidence.py validity test --studio build/windows-msvc-ninja/Release/midigenesis_ws.exe`
   -> `r6_validity_cards_cite_results: OK` (planted results; nothing of record).
3. `python -I scripts/experiments/evidence.py validity summary-check` -> `r6_validity_summary: OK (...)`.
4. `ctest --preset agent-ninja-release -R "^(governance\.r6_validity_cards_cite_results|docs\.r6_validity_summary)$"`
   (Total Tests: 2), plus `-R "^(governance|docs)\."` and core.r6_metric_cards.
5. After MG-769 and the E41/E43/E44 runs of record: `validity write --studio <exe>`, commit the regenerated files.
