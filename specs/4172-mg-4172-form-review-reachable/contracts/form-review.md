# Contract: form review routes (MG-4172)

## `midigenesis_ws studio analyze form-review [--project DIR | --input SONG] [--branch NAME] [--json]`
- Reads the head of `--branch` (default `main`); writes nothing; no provider.
- `--json`: the studio envelope with `result = {"schema": "mg.form_review/1", "branch", "revision", "review", "text"}`.
- Without `--json`: `text` only:
  - one line per section: `<label>  bar <bar>, <bars> bars: <role>` plus ` of <reference>` for return and development;
  - `scheme: <scheme>`; `climax: <section>` or `climax: none`;
  - one line per finding: `<severity> <code> bar <bar> <section>: <explanation>`.
- Failures: `orch.form.no_sections` (exit 5); an unknown branch `ws.service.branch` (exit 2); a missing folder,
  or a path that is a file, `ws.cli.not_found`, and a folder without a song workspace `ws.cli.not_workspace` (both exit 3).

## MCP `score.form` (read only)
- Arguments: `session_id`, `project_id`, optional `candidate_id` (as `score.sections`).
- Result: `{"revision", "candidate", "review"}`; not paged; names as in every MCP answer (MG-3551).
- Failures: `orch.form.no_sections`; `mcp.workspace.unknown_session`, `mcp.workspace.unknown_project`,
  `mcp.inspect.not_open`, `mcp.workspace.unknown_candidate`, `mcp.inspect.candidate_mismatch`.

## Both
- `review` is `formReviewToJson(analyseForm(...))` of the route's input, unchanged.
