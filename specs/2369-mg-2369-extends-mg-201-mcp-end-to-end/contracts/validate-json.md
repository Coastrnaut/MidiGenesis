# Contract: `midigenesis mgl validate PLAN --json` (MG-2369)

stdout: one JSON object, the same data as the MCP `mgl.validate` structured result:

```json
{"diagnostics":[{"code":"...","column":0,"hint":"...","line":0,"message":"...","path":"","severity":"error"}],"ok":false}
```

- `path`, `line`, `column` are always present (empty string / 0 when unknown); `hint`, `fixes` when present.
- At most 100 diagnostics (the shared cap; the last kept entry follows the MGL bounding rule).
- `flags` when the plan has song flags.
- stderr lines and exit codes are unchanged; `--lint` and `--value-ranges` output unchanged.
