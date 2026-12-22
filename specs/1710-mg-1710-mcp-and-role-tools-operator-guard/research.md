# Research: MG-1710

- Decision: path-like = any empty, `.` or `..` segment between `/`, or a leading/trailing `/`. Rationale: these are the
  forms a path resolver would interpret; nested names like `draft/take-2` stay valid. Alternative: forbid `/` entirely
  (rejected: branch names may be nested).
- Decision: existence via `WorkspaceService::branches()` after open, archived branches refused. Rationale: the service
  is the single source of branch records. Alternative: let song.merge fail later (rejected: AC-3 says at launch).
- Decision: AC-2 proven through `ToolRegistry::call("mgl.lint")` of the built-in registry, the same path MCP clients use.
