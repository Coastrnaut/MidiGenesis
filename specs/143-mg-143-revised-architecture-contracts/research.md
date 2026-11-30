# Research: MG-143
## Include detection
- **Decision**: strip `//` and `/* */` comments and string literals line-wise, then match `^\s*#\s*include\s*[<"]([^>"]+)[>"]`.
- **Alternative**: compiler `/showIncludes` (needs a configured build; transitive system headers add noise).
## Link detection
- **Decision**: parse `target_link_libraries(<target> ...)` (multi-line aware) from every CMakeLists.txt; resolve only direct edges plus transitive closure over project targets (mg_core, mg_qtsupport, mg_gui).
- **Rationale**: catches CLI→mg_gui→Qt transitively.
## ADR format
- **Decision**: Markdown with `## Status`, `## Context`, `## Decision`, `## Consequences`, `## Rules` (rule ids as list items); status line must contain "Accepted".
