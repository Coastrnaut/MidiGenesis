# Research: MG-2984

- Decision: classify from `StructuredResponse` (provider.h) plus a caller-supplied attempt time.
  Rationale: every adapter (Claude, local compatible, CLI, mock) already returns it with normalised stop reasons and typed
  failures. Alternatives: the MG-372 failure class (covers failures only, not answers that arrived); rejected as the only
  source, it stays the retry decision.
- Decision: class order failed > refusal > context_exhausted > truncated > empty > answered.
  Rationale: a failure has no usable answer; refusal and context stops are not output-limit cuts (MG-1141 FR-002); a cut answer
  with tool calls is still cut. Alternatives: answered-with-warning flags; rejected, one class per attempt is easier to count.
- Decision: visible bytes = `text.size()` (UTF-8 bytes); `contentBlocks` never read.
  Rationale: MG-1214 keeps the blocks opaque (never logged, hashed or shown). Alternatives: counting characters; rejected,
  bytes are what was received.
- Decision: mock is decided by `isMock` or provider kind Mock; either makes the runtime kind `mock`.
  Rationale: a scripted response may carry a real-looking provider kind; mocks never count as real models.
