# Quickstart: check MG-5228

Needs a build of the route test and of the studio tests. Stand-ins only: no network, no key, no real Claude Code.

```powershell
ctest --preset agent-ninja-release -R "mg_5228|api_verb_route|claude_cli_studio_route|mg_4803|mg_5284|safe_questions" -j 8
```

| Check | Expected |
|---|---|
| `backlog.mg_5228.*` | the cases of the table "How each requirement is shown" in [spec.md](spec.md) |
| `api_verb_route` | its old cases as before, with `kept_closing_line` and `kept_line_of_a_lost_record` |
| the others | as before |
