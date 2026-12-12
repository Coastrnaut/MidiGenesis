# Data model (MG-1258)

No stored data changes. The validation result keeps its shape:

- `PlanCheck.diagnostics`: load + preview + engine-stage errors (bounded, with offered fixes as before).
- `PlanCheck.preview->diagnostics`: preview + engine-stage errors; `preview->ok` false when the stage added an error.
- Engine-stage diagnostic: severity error, code from the compile (`mgl.compile.engine_failed`, `mgl.patch.*`, ...),
  location, path, message and hint as the compile produced them.
- MCP `mgl.lint` finding for an engine-stage error: rule = code, severity error, line/column/path/message/hint, empty
  track/section/theme; `ok` false, `errors` counts it.
