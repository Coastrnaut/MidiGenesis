# Data model: MG-831

- **Diagnostic** (existing, mg_core): severity (error|warning|note), code, message, path (JSON pointer), line, column, hint.
  MCP JSON adds optional `hint` (string, present when non-empty).
- **Validation result**: `ok` (MCP) / exit code (CLI: 0 ok, 4 parse, 5 validation); `ok == (exit == 0)`.
- **Parity source**: name, bytes, origin (corpus file | guide doc block | generated oversize), transport-carriable flag
  (non-empty, valid UTF-8, <= 262144 characters).
- **Pickup warning**: code `mgl.compile.pickup_empty`, severity warning, path `/pickup`; emitted iff `PICKUP` is set and no
  PATCH NOTE has `AT BAR 0`.
