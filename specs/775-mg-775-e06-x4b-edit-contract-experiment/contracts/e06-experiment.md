# Contract: E06 analysis

- Entry: `analyze(ctx) -> dict`, called by run_experiment.py for E06; uses `ctx.studio("release", "midigenesis_ws",
  args)`, `ctx.workspace_import("release", song, dir, 20261203)` and `ctx.mcp("release", dir, calls)` only.
- `Context.mcp(config, workspace, calls, grants=("--grant-propose", "--grant-merge", "main"), timeout=300)` ->
  `(exit code or None, [result per call])`; a result is `{"ok": bool, "data": structuredContent or None, "error_code":
  str or None, "text": str}`; one attempt line per call: `{kind: "mcp", program: "midigenesis_ws_mcp", tool, exit,
  grants, ok, error_code, answer_sha256}`.
- Outcome words: support | null | contrary | not_estimable (spec FR-009). Primary keys: metric, estimate, k, n,
  interval, interval_method, p_raw, test, p0, support_raw, mde.
- Files beside the result: cases.json (copy of the frozen set), cases-result.json.
