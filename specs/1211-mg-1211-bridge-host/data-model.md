# Data model: MG-1211

- **BridgeHost options** (from ToolLoopOptions): maxIterations, maxToolCallsPerTurn, maxInvalidInputs, maxResultChars,
  resultBoundBytes, correlationId (empty → `bridge-<n>`), journal.
- **Host record**: `log` (ToolLoopEvent list), `toolCallsExecuted`, `replayedToolResults`, `invalidInputs`, `calls`,
  `stopped`, `failure` (ProviderFailure), `toolsCalled` (names in order).
- **States**: Serving → Stopped (unknown tool, invalid-input limit, call cap, journal refusal). Stopped is final.
