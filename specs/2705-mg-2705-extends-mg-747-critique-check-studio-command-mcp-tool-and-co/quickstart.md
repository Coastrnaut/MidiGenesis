# Quickstart: critique check sources

```text
midigenesis_ws studio critique check --critique tests/r6/critique/check/planted.txt --facts tests/r6/critique/check/facts.json --sources --json
midigenesis_ws studio critique rates --labelled tests/r6/critique/validation_set/statements.jsonl --facts tests/r6/critique/validation_set/facts.json --json
ctest -R "critique_evidence|critique_rates|critique_sources|agent_findings|r6_critique|r6_commentary_guard"
```

Expected: every matched statement names its fact and place; the rates on the 600 statements are 0 of 200, 0 of 200 and 0 of 400;
the MG-747 tests pass unchanged. ([contract](contracts/critique-sources.md), [data model](data-model.md))

## Results

Windows Release build of the feature branch, 2026-12-21. Every fault was planted in the source, built, tested and taken out again.

| Planted fault | Failing test |
|---|---|
| A source that starts one bar late | `core.critique_evidence`: "bars 9-16" and `cli.studio_critique_sources` |
| An id found inside a longer id | `core.critique_evidence`: "r1 is not cited by r10", "not cited by call-r1" |
| A rate of 0 for an empty total | `core.critique_rates`: "an unavailable rate is null, not 0" |
| The tool declared as writing | `mcp.critique_sources` |

On the 600 labelled statements the rates are 0 of 200, 0 of 200 and 0 of 400.

Final run after `git merge main` (batches G and H), 2026-12-21: `ctest --preset agent-ninja-release` over the language, command line,
MCP, prompt, planner, studio, editor, theory, key, critique, UX, untrusted-text, tool-safety and generated-reference tests
(regex in the group report): 847 of 847 passed, 1 skipped (`mcp.export_musicxml_xsd`, no XSD validator on this machine).
`governance.interface_index` and `governance.r6_test_honesty` passed.
