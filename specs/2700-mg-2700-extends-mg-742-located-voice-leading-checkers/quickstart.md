# Quickstart: voice-leading details

```text
midigenesis_ws studio theory check --input SONG --details --style power_chords --json
ctest -R "voice_details|voice_no_change|voice_chord_labels|studio_theory|r6_theory_voice|theory_check"
```

Expected: split parts with their lines, intended parallels apart from findings, one row per part pair; without `--details` no changed byte.
([contract](contracts/voice-details.md))

## Results

Windows Release build of the feature branch, 2026-12-21. Every fault was planted in the source, built, tested and taken out again.

| Planted fault | Failing test |
|---|---|
| Triads count as power chords | not caught at first: the test moved from a major to a minor triad. With two major triads `core.voice_details` fails |
| One moment too many in a pair | `core.voice_details` and `core.voice_no_change` (24 of 24 songs) |
| Mixolydian has a leading tone | `core.voice_details`: "none applies in mixolydian" |
| A theory command without a test case | `cli.studio_theory_commands`: "the command 'theory export-notes' has no case here" |

Final run after `git merge main` (batches G and H), 2026-12-21: `ctest --preset agent-ninja-release` over the language, command line,
MCP, prompt, planner, studio, editor, theory, key, critique, UX, untrusted-text, tool-safety and generated-reference tests
(regex in the group report): 847 of 847 passed, 1 skipped (`mcp.export_musicxml_xsd`, no XSD validator on this machine).
`governance.interface_index` and `governance.r6_test_honesty` passed.
