# Research: MG-1216

- Decision: build the single-turn argv with group A's `buildCliArgs` (the same builder the run uses) and a placeholder
  system prompt. Rationale: the plan shows the exact flags the run passes. Alternative: hand-written list (drift risk).
- Decision: loop template = group B runner order (`-p --output-format stream-json --verbose --model M --max-turns N
  --system-prompt <..> --mcp-config <cell folder>/mcp.json --strict-mcp-config --allowedTools <tools>`) + the MG-1215
  isolation extras. Rationale: the runner owns the argv; the template states it.
- Decision: `dryCaps("claude-cli")` returns only a note. Rationale: Q3, nothing is booked.
