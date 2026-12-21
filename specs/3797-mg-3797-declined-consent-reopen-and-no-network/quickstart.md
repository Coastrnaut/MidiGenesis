# Quickstart: MG-3797

Prerequisite: a Release build of `mg_studio_tests`. All windows are offscreen; the key store is in memory.

```text
ctest --preset agent-ninja-release -R "^backlog\.r8_301\.ac0[23]_|^test_(guided_tour|start_screen|declined_consent_offline|level_presenter|levels.*)$"
```

Expected: all pass.

## Fail checks (put back afterwards, never committed)

| Changed | Must fail |
|---|---|
| The window no longer ends an open tour when it closes | `backlog.r8_301.ac02_reopen_no_key_prompt_no_tour` |
| The start screen offers the tour in every state | `backlog.r8_301.ac02_reopen_no_key_prompt_no_tour` |
| Opening a project file looks up the stored key | `backlog.r8_301.ac03_no_request_on_any_route` |
| The planted request is not made | `backlog.r8_301.ac03_no_request_on_any_route` |

Results are recorded in analysis.md.
