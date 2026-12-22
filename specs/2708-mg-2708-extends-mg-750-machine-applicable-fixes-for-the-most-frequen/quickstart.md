# Quickstart: MG-2708

1. `midigenesis mgl fix-preview tests/fixtures/mgl/cli/fix_preview.mgl` shows the changed line, the notes and `safe to apply`.
2. Add `--base SONG.mgproj --bars 3..4` to compare with a song for two bars.
3. `midigenesis studio mgl repair --mgl PLAN --provider mock --counterexamples --json` shows the block that is sent.
4. `ctest --preset agent-ninja-release -R "fix_preview|repair_counterexamples|^mgl\.fix_"` runs all tests of this feature.

## Results

Windows Release build of the feature branch, 2026-12-21. Every fault was planted in the source, built, tested and taken out again.

| Planted fault | Failing test |
|---|---|
| No refusal for a changed locked phrase | `mgl.fix_preview`: "a planted change of the locked phrase is refused" |
| No refusal for a changed metre | `mgl.fix_preview`: "a planted metre change is refused" |
| The broken statement stays on the keep list | `mgl.repair_counterexamples` (10 checks) and `cli.studio_mgl_repair_counterexamples` |
| Every counterexample is hard | not caught at first; `mgl.repair_counterexamples` now checks that a warning is soft and an error is hard |

The four planted faults of User Story 3 are part of the four `mgl.fix_*` tests: each test plants its own fault and must report it.
The locked-phrase check uses another engine for the pad. A changed tempo is refused earlier, by the compiler
(`mgl.compile.timeline_mismatch`), so it does not reach the lock check.

Final run after `git merge main` (batches G and H), 2026-12-21: `ctest --preset agent-ninja-release` over the language, command line,
MCP, prompt, planner, studio, editor, theory, key, critique, UX, untrusted-text, tool-safety and generated-reference tests
(regex in the group report): 847 of 847 passed, 1 skipped (`mcp.export_musicxml_xsd`, no XSD validator on this machine).
`governance.interface_index` and `governance.r6_test_honesty` passed.
