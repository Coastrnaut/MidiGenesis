# Data model: studio action audit (MG-694)

- Coverage (string): `studio:<command id>` | `planned:R6-NNN` | `none:<reason key>` (IA) | `legacy:<reason key>`
  (legacy) | `mcp:<reason key>` (MCP) | `unmapped` (no map entry; always a defect).
- IA row: id, kind (action | dialog), name, task, coverage kind, coverage value (command id, R6 id or reason text).
- Legacy row: program (midigenesis | midigenesis_ws), command (words joined by one space), coverage kind, value.
- MCP row: tool, coverage kind, value, matched (exact name or prefix).
- Experiment row: entry (Exx), span (as written), program, command words, classification (studio | planned |
  violation), value (command id, R6 id or the violating command).
- Summary: counts per section, per coverage kind, `violations`, `unmapped`.
- Map: `schema` `mg.studio.action_audit.map/1`, `reasons` {key: text}, `ia` {id: coverage}, `legacy`
  {"<program> <command>": coverage}, `mcp` {tool or prefix.*: coverage}, `planned_commands` {studio words: R6 id}.
