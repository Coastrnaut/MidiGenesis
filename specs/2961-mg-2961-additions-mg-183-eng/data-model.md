# Data Model: MG-2961

- **Code-execution word set**: 15 lowercase words (research Decision 2); a text matches when any segment (split on
  `.`, `_`, `-`, `/`, space, compared lowercase) equals a word.
- **Registration refusal**: code `mcp.registry.forbidden_name` (name match, checked first) or
  `mcp.registry.forbidden_capability` (capability match); the registry is unchanged.
- **Shipped registry finding**: registry label, tool name, reason (`forbidden name`, `forbidden capability`,
  `approve/lock tool`, `merge tool without grant`, `role over 20`, `role tool not read/analyze/propose`).
