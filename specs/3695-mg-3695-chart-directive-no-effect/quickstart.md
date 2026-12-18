# Quickstart: MG-3695

1. Build Release (agent-ninja-release, through the build token).
2. Run `mg_core_tests chart_format3_check`. Its planted block covers:
   - CHART 3 with SOUND and PROGRAM: 2 warnings on the right lines, accepted, rules /6;
   - a bad SOUND: only its error;
   - CHART 2: no warning, rules /4;
   - MIDI identical with and without the lines, in both versions.
3. Run ctest with the regex `chart_reference|chart_format3|^(chart|mgl|nollm)\.`.

## Recorded results

(filled in after implementation)
