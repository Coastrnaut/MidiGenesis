# Contract: resource grants (MG-2366, extends MG-196 and MG-197)

| Method | Policy lacks the capability | Policy grants it (default) |
|---|---|---|
| `resources/list` | fixed resources gated by `catalog.read` omitted | 4 fixed resources, unchanged bytes |
| `resources/templates/list` | project-summary template omitted (`score.read`) | template listed, unchanged bytes |
| `resources/read` fixed URI | -32602 "Resource not available", data.reason `mcp.permission.denied` | content |
| `resources/read` summary URI | -32602 "Resource not available", data.reason `mcp.permission.denied` (also when the session restriction lacks `score.read`) | content |
| `resources/read` unknown URI | -32602 not found (data.uri) | same |

- Every entry declares exactly one capability, from {`catalog.read`, `score.read`}; never `candidate.write`,
  `export.render` or `project.mutate`.
- No tool, capability, command-line option or schema literal is added.
