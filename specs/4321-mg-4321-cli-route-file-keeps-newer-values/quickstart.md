# Quickstart: checking MG-4321

The stand-in for Claude Code only; the real program is never started.

1. Build `test_claude_cli_studio_route` and `test_cli_send_preview` in Release and run both: all green.
2. Run `lastCallStartsOnce` ten times in a row: each time 50 rounds with exactly one start.
3. Compare the texts in the output of `replacedValueIsNamed`, `otherModelNeedsANewPreview` and `damagedFileStartsNothing` with [contracts/settings-file.md](contracts/settings-file.md).
4. By hand, with the stand-in: open the studio twice, lower the pause limit in one, press Apply for another model in the other; the file holds both.
5. Planted faults: one build each, taken back afterwards. A fault that turns no test red, or another one, is a finding.
