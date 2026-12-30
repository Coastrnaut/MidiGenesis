# Quickstart: MG-5352

Build `test_mcp_edit`, `test_mcp_harmony`, `test_mcp_generators`, `test_mcp_rhythm`, `midigenesis_mcp` and `midigenesis_ws_mcp` (Release), then:

```text
ctest --preset agent-ninja-release -R "mcp|untrusted_text_boundary|tool_safety|toolsafety"
```

Expected: all pass, once the two goldens named in the plan are renewed with their own tools (only the lines of the eight tools may differ). At the commit of the test
test_mcp_edit is red: "dropped_notes" is missing and the refusal has no advice. See [contracts/left-out-notes.md](contracts/left-out-notes.md).
