# Quickstart: key evidence for a phrase

```text
midigenesis_ws studio theory key --input SONG --bars 5-8 --json
midigenesis_ws studio theory key --input SONG --sections --json
ctest -R "key_phrase|key_all_modes|key_invariance|song_card_key|r6_key_|r6_theory_key|studio_theory|key_batch|song_content"
```

Expected: the phrase's own key with evidence; ties name all keys; the existing key tests pass unchanged. ([contract](contracts/key-phrase.md))

## Results

Windows Release build of the feature branch, 2026-12-21. Every fault was planted in the source, built, tested and taken out again.

| Planted fault | Failing test |
|---|---|
| One profile value changed (4.38 to 4.48) | `core.key_all_modes` (8 records) |
| The notes-only mode reads the chord map | `core.key_all_modes` and `core.key_invariance` |
| One key named for a tie | `core.key_phrase`, `core.song_card_key_tie`, `core.key_all_modes` |
| A phrase that reads the whole song | `core.key_phrase` (6 checks) |

The record `tests/r6/theory/key/key_all_modes.txt` was written by the program from the shipped estimator and read through once.

Final run after `git merge main` (batches G and H), 2026-12-21: `ctest --preset agent-ninja-release` over the language, command line,
MCP, prompt, planner, studio, editor, theory, key, critique, UX, untrusted-text, tool-safety and generated-reference tests
(regex in the group report): 847 of 847 passed, 1 skipped (`mcp.export_musicxml_xsd`, no XSD validator on this machine).
`governance.interface_index` and `governance.r6_test_honesty` passed.
