# Quickstart: MG-3809

1. `midigenesis mgl examples --out reference.md` writes the corrected reference.
2. Save one of its examples and run `midigenesis mgl validate --lint FILE`: no finding.
3. `ctest --preset agent-ninja-release -R "^mgl\.served_guide_examples_lint_clean$"` checks the command, the MCP guide and the prompt.

## Results

Windows Release build of the feature branch, 2026-12-21. Every fault was planted in the source, built, tested and taken out again.

| Planted fault | Failing test |
|---|---|
| `midigenesis mgl examples` serves the older text | `mgl.served_guide_examples_lint_clean`: 10 warnings with example and line, "differs from the MCP guide" |
| The MCP guide serves the older text | the same test: 10 warnings in the guide, 10 in the prompt `learn_mgl`, the wrong SHA-256 in the description |

The second fault made the plan prompt checks (versions 1 to 7) fail as well, because they compare with the served text.
The regenerated reference has the corrected examples; the older text is unchanged for plan prompt versions 1, 2, 3, 5 and 6.

Final run after `git merge main` (batches G and H), 2026-12-21: `ctest --preset agent-ninja-release` over the language, command line,
MCP, prompt, planner, studio, editor, theory, key, critique, UX, untrusted-text, tool-safety and generated-reference tests
(regex in the group report): 847 of 847 passed, 1 skipped (`mcp.export_musicxml_xsd`, no XSD validator on this machine).
`governance.interface_index` and `governance.r6_test_honesty` passed.
