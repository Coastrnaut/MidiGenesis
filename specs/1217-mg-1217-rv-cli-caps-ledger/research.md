# Research: MG-1217

- Decision: the weekly reading comes from a lane-kept file. Rationale: mg_real_run never runs or queries Claude Code
  (brief, owner Q6); the lane driver (group D) owns the reading. Alternative: parse the CLI's own usage output (would
  need running the CLI; refused).
- Decision: no estimated-USD ceiling. Rationale: owner Q3 replaced it with the weekly stop. Alternative: gap analysis C3
  ceiling with stream kill (would need a stream hook in group A/B code).
- Decision: output cap on loops via `CLAUDE_CODE_MAX_OUTPUT_TOKENS` in the runner's `extraEnv`, as group A does for
  single-turn cells. Recorded as the value used (approximate per gap analysis).
