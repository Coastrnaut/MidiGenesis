# Contract: CLI tool census record (MG-1213)

```json
{
  "backend": "cli", "mock": true, "pass": true, "tools": 3,
  "expected": [{"name": "read_track", "digest": "<sha256 hex>"}],
  "offered":  [{"name": "read_track", "digest": "<sha256 hex>"}],
  "extra": [], "missing": [], "changed": [], "duplicate": [],
  "cli_offered": ["mcp__mgcell__read_track"] | "not_reported",
  "cli_unexpected": [],
  "used": ["read_track"], "used_not_offered": [],
  "divergences": {"strict": "not_enforced_by_cli; host validates every input",
                  "per_turn_call_limit": "whole-loop cap (MG-1211)"}
}
```

Digest: SHA-256 (lowercase hex) of the canonical JSON dump of `{"description","inputSchema","name"}`. `expected` and
`offered` are sorted by name. Keys are stable; new keys may only be added.
