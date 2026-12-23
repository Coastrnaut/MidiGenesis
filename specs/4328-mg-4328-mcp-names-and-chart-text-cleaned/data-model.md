# Data Model: MCP tools give names and chart text only cleaned and with the right to read (MG-4328)

No stored format changes.

## Tool

| Field | Rule |
|---|---|
| rights | as today |
| rights for a stored song | new, empty for all but `chart.from_score` and `chart.format_preview` (`score.read`); needed when the call has `project_id` |

## Answers

| Answer | Field | Rule |
|---|---|---|
| `workspace.open_session` | `name` of a root | always `Projects folder`; `root_id` stays |
| `workspace.list_projects`, `workspace.open_project` | `name`, `title` | cleaned name |
| `candidate.create`, `candidate.list`, `edit.*` | changed tracks and sections, scope, approver | cleaned name, the same as in `score.summary` |
| `score.motifs` | theme `name`, `from`; `provenance` | cleaned name |
| `song.info` | `title`, branch `name` | cleaned name; `id` stays |
| `song.history` | `author`, `reason`, `scope` | cleaned name |
| `chart.from_score`, `chart.format_preview` with a stored song | `text`, `diff`, `old`, `new`, messages, lane names | cleaned line by line, comments stay |
| the same two | `replaced_lines` | list of line numbers, from 1, at most 1000; missing when empty |
