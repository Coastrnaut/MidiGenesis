# Quickstart: MG-5371

Build `mg_core_tests`, `mg_qt_tests`, `midigenesis_mcp` and `midigenesis_ws_mcp` (preset `agent-ninja-release`), then:

```text
ctest --preset agent-ninja-release -R "mg_5371|untrusted_text_boundary|mcp|tool_census|role_texts"
```

Expected: `backlog.mg_5371.song_text_marked` passes, and the other tests pass. Changed on purpose in tests/fixtures/mcp/interop: one line each in legacy, modern and noise, and the 55 hashes of the marked tools in tools.catalog.txt; the field is the only difference.

By hand: start `midigenesis_mcp`, ask for `tools/list` and then for `score.summary` of a project; both show the field as in [contracts/field.md](contracts/field.md). `metrics.catalog` doesn't.
