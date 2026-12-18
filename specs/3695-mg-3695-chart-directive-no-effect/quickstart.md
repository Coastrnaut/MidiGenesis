# Quickstart: MG-3695

1. Build Release (agent-ninja-release, through the build token).
2. Run `mg_core_tests chart_format3_check`. Its planted block covers:
   - CHART 3 with SOUND and PROGRAM: 2 warnings on the right lines, accepted, rules /6;
   - a bad SOUND: only its error;
   - CHART 2: no warning, rules /4;
   - MIDI identical with and without the lines, in both versions.
3. Run ctest with the regex `chart_reference|chart_format3|^(chart|mgl|nollm)\.`.

## Recorded results

- `mg_core_tests chart_format3_check` printed `chart_format3_check: OK`. The MG-3695 block passed:
  - CHART 3 gave warnings on lines 6 (SOUND) and 8 (PROGRAM), was accepted with 0 errors, and reported rules `/6`;
  - a SOUND line with 200 gave only `chart.range.value`;
  - CHART 2 gave no warning and reported rules `/4`;
  - the MIDI was identical with and without the lines, for CHART 2 and CHART 3.
- Targeted ctest (`chart|mgl|nollm|factory|^catalog\.`): 289/289 passed, including core.chart_reference and
  core.chart_format3.
- `ctest --preset agent-ninja-product`: 2361/2361 passed (export.musicxml_xsd skipped as usual).
- After merging origin/proto/1217 at 022bec9ac: rebuilt, and re-ran the targeted tests: 290/290 passed. Catalog metadata-check: 293 entries, 0 problems.
