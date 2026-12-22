# Research: MG-1954

## R1 Where the stream knows the stop reason
- Decision: the streamed route records that a tool input did not parse at `content_block_stop` and decides the code in
  `result()`, after `message_delta` gave the stop reason.
- Rationale: in the Messages streaming protocol `stop_reason` arrives in `message_delta`, after the blocks close, so the
  parse site cannot know the stop reason. The first failure still wins: the deferred failure is returned ahead of any
  later failure, and an incomplete stream with a bad input keeps `stream.malformed` (same as before).
- Alternatives: keep failing at the parse site and rewrite the code later (loses the order guarantee); buffer events
  (larger change).

## R2 Classifier signature
- Decision: `ProviderFailure toolArgumentsFailure(StopReason stop, const std::string& malformedCode, const std::string&
  malformedMessage, const std::string& tool = "", int httpStatus = 0)` in `midigenesis/ai/toolloop.h`.
- Rationale: both routes pass their own malformed code and message, so FR-007's byte-identity holds for non-limit stops.

## R3 Loop handling of a limit stop with tool calls
- Decision: `tool.arguments_truncated` (LimitExceeded) when `toolCalls` is non-empty; `tool.truncated` otherwise.
- Rationale: spec edge case: a call at the limit may be incomplete in meaning even when it parses.

## R4 Budget counting
- Decision: count `usage.outputTokens` of every reply (sent or saved) while every reply reported usage; once one did not,
  tools stay withheld for the rest of the loop (Clarifications).
- Rationale: matches the loop's existing `usageComplete` rule; conservative.
- Alternatives: estimate from characters (rejected: spec says tokens).

## R5 Record classes
- Decision: `fullsong_records.cpp` and `role.cpp` map `tool.arguments_truncated` to their truncated class.
- Rationale: FR-008; no new class appears in counts.

## R6 Qt route test
- Decision: one QtTest case in `test_local_compatible` with the existing loopback `MockHttpServer`.
- Rationale: the only offline way to exercise the compatible parse site; no network beyond loopback, no provider.
