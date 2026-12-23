# Quickstart: MCP tools give names and chart text only cleaned and with the right to read (MG-4328)

The real servers over their normal connection, with songs of the test. No provider.

```powershell
ctest --preset agent-ninja-release -R "^(backlog\.mg_4328\..*|backlog\.mg_3551\..*|mcp\.(end_to_end|ws_stdio_flow|chart_cli_parity)|test_mcp_permissions|test_mcp_role_tools)$"
```

Expected: all pass. Planted faults:

| Patch | Fails |
|---|---|
| `planted-4328-mgl-read-is-enough.patch` (the rights of today) | `backlog.mg_4328.chart_needs_score_read` |
| `planted-4328-open-project-raw-title.patch` (the answer of today) | `backlog.mg_4328.no_answer_holds_a_planted_value` |
| `planted-4328-root-folder-name.patch` (the answer of today) | `backlog.mg_4328.root_folder_name_is_hidden` |
| `planted-4328-comments-dropped.patch` | `backlog.mg_4328.patch_keeps_comments` |
| `planted-4328-patch-takes-cleaned-block.patch` | `backlog.mg_4328.no_placeholder_in_the_song` |
