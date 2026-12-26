# Data Model: MG-1363

- `CeilingVerdict` { int loopCalls; int transportCalls; int reservedRequests; int expectedCalls; FinalTurn finalTurn;
  bool stoppedByTool; bool pass; std::vector<std::string> reasons; }  expectedCalls = maxIterations + (finalTurnWithoutTools ? 1 : 0)
  when limitReached. Reasons: `ceiling.hidden_call` (transport > loop), `ceiling.over_reservation` (transport >
  reserved), `ceiling.final_not_text` (finalTurn Invalid), `ceiling.no_declared_stop` (limit reached, final turn off,
  not NotSent), `ceiling.missing_call` (transport < loop), `ceiling.final_not_answered` (limit reached, final turn
  authorized, but it ended Refused or NotSent).
- `AttemptRecord.armWaitMs` (int64, -1 = not set). Set only for a not-retried 429 under `holdNextAfterRateLimit`.
- `RetryPolicy.holdNextAfterRateLimit` (bool, default false). `validateRetryPolicy` unchanged.
