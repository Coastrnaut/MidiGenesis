# Data model: MG-1953

- RoleToolPolicy.maxCallsPerTurn: int, default 8; callsPerTurn() = clamp(1..8).
- Provenance.callsPerTurn: int (8 default); JSON `calls_per_turn` written only for tool-loop provenance when != 8.
- ToolLoopOptions.stopAfterTool: optional predicate (call, outcome) -> bool; ToolLoopResult.stoppedByTool: bool.
- PlanLoopResult: ok, plan (text), checks (vector of {valid, messages}), requests sent, loop result.
