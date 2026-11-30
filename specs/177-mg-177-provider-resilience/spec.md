# Feature Specification: MG-177 Provider resilience

**Feature Branch**: `main` (spec directory `177-mg-177-provider-resilience`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-177 Provider resilience: Handle 401, 403, 429, 5xx, refusal, overload, invalid JSON and context exhaustion. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Typed failures, backoff, no silent remote fallback. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals. No real provider is contacted (127.0.0.1 mock servers, fake keys).

- Q: Where does a response that the model stopped because its context window was full become a typed failure, given the historical MG-168 parser test expects it to parse as a successful message? → A: The parsing helper keeps its historical behaviour; the adapters' send path normalises such a response into a "context exhausted" failure (non-retryable) before returning it, so callers always get the typed failure.
- Q: Which kinds does the resilient retry policy retry, and with what defaults? → A: Rate limited, overloaded, server error, timeout and network; 2 retries; base 500 ms; cap 8 s; jitter fraction 0.2 with a fixed seed per provider instance (mirrors the documented SDK range 0.5-8 s).
- Q: Is the jitter random? → A: Deterministic: a seeded generator (seed configurable, default 0x4D47) so tests and audit replays see the same waits; the value only spreads load, it carries no security meaning.
- Q: May a fallback follow a failure caused by consent, policy or budget refusal? → A: Yes, to a local/offline provider only (nothing remote is contacted), with the visible notice; never after a user cancellation.
- Q: How is "malformed response" retried? → A: Not automatically: a malformed body is usually deterministic for the same request; the caller can retry explicitly.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every provider problem has a clear, typed answer (Priority: P1)

When a model provider (Claude or a local/approved OpenAI-compatible server) fails, the user and the
calling code get a typed failure that says what happened and what to do: rejected key (401),
missing permission (403), rate limit (429), spend limit, server error (5xx), overload (529 or
equivalent), the model declining (refusal), an answer that is not valid JSON or not the expected
shape, and a conversation too long for the model's context. Each kind has a stable code, a
"retryable" flag, and a short remediation hint (for example "re-enter the API key in provider
settings"). Messages never contain the key, prompt text or response bodies beyond a short provider
error excerpt.

**Why this priority**: Acceptance "typed failures"; without them callers cannot decide between
retrying, asking the user, or falling back.

**Independent Test**: A local test server answers each status/body in turn; for both provider
adapters the resulting failure kind, retryable flag and remediation hint match a table written
before the implementation.

**Acceptance Scenarios**:

1. **Given** a 401 answer, **When** a request is sent, **Then** the failure kind is authentication, not retryable, and the hint mentions the key.
2. **Given** a 403, 404 or 400 answer, **Then** the kinds are permission, not found and invalid request, none retryable.
3. **Given** 500, 502, 503, 504 or 529 answers, **Then** the kinds are server error, timeout or overloaded, all retryable.
4. **Given** a 200 answer whose body is not JSON, is truncated, or lacks the expected message shape, **Then** the failure is "malformed response", not retryable automatically.
5. **Given** a refusal from the model, **Then** the failure is "refusal" with the category if given, not retryable.
6. **Given** a context-exhaustion answer (an input too long for the model, or a response stopped because the context window was full), **Then** the failure is "context exhausted", not retryable, with the hint to shorten the request or the score context.
7. **Given** a user-set spend limit answer (HTTP 400 whose message starts "You have reached your specified ... API usage limits"), **Then** the failure is "spend limit", not retryable.

---

### User Story 2 - Transient failures are retried with bounded backoff (Priority: P1)

Rate limits, overload, server errors, timeouts and dropped connections are retried a small, bounded
number of times with increasing waits (exponential backoff with jitter, capped), always honouring a
provider's own "retry after" and "do not retry" signals. Every retry is visible and budget-checked
(the MG-176 ledger), and cancellation stops waiting at once.

**Why this priority**: Acceptance "backoff"; transient failures are common and should not reach
the user when a short wait fixes them, but retries must never become hidden spend.

**Independent Test**: With a fake clock and a deterministic jitter seed, three consecutive 529
answers followed by success produce waits that follow the documented backoff formula and exactly 4
requests; with a retry bound of 2 the same server sees exactly 3 requests.

**Acceptance Scenarios**:

1. **Given** the resilient retry policy, **When** the provider answers 529, 503, then 200, **Then** 3 requests are made, the waits are backoff(0) and backoff(1), and the result is the success.
2. **Given** `retry-after: 2`, **Then** the wait is 2 s regardless of the backoff formula.
3. **Given** `x-should-retry: false` on a 500, **Then** no retry happens.
4. **Given** 401, 403, 400, refusal, malformed response or context exhaustion, **Then** no retry happens (exactly 1 request).
5. **Given** the default policy of MG-176 (rate limits only), **Then** behaviour is unchanged (historical tests keep passing).

---

### User Story 3 - No silent remote fallback (Priority: P1)

When the chosen provider fails, MidiGenesis may fall back only to an offline or local provider, and
it says so: the result carries a visible notice naming the primary failure and the provider that
answered instead. A remote provider is never used as a fallback; a cancelled request is never
"rescued" by a fallback; and the deterministic offline planner remains the final fallback.

**Why this priority**: Acceptance "no silent remote fallback"; hard project rule.

**Independent Test**: A failing local primary with a remote-capable fallback configured: nothing is
sent to the fallback (0 requests at its test server) and the result is "remote fallback refused";
with a local fallback, the result comes from it and the notice names the primary failure.

**Acceptance Scenarios**:

1. **Given** a remote fallback, **When** the primary fails, **Then** the fallback server receives 0 requests and the failure kind is "remote fallback refused".
2. **Given** a local fallback, **When** the primary fails with overload, **Then** the fallback answers and the notice says "primary failed (overloaded); answered by <fallback>".
3. **Given** the primary was cancelled by the user, **Then** no fallback is attempted.

### Edge Cases

- Unknown HTTP status in the 4xx range -> invalid request; unknown 5xx -> server error.
- A 429 without `retry-after` and without the spend-limit code -> rate limited, retryable, backoff applies.
- A 429 ramp-limit answer (`error.details.error_code` `ramp_limit_exceeded`) is a rate limit: honour `retry-after`.
- Response larger than the transport bound -> malformed response (existing MG-168 rule).
- Valid JSON that is an empty object, or OpenAI-compatible `choices` missing -> malformed.
- OpenAI-compatible servers report context overflow in varying ways: an error object with code `context_length_exceeded` or a message mentioning "context length", "context window" or "maximum context" -> context exhausted; anything else stays invalid request.
- Backoff never exceeds the configured cap; total wait of one call never exceeds the maximum retry wait.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST classify provider outcomes into typed failure kinds including authentication, permission, not found, invalid request, rate limited, spend limit, overloaded, server error, timeout, network, malformed response, refusal and a new kind "context exhausted", each with a stable code and retryable flag.
- **FR-002**: Every failure kind MUST have a user-facing remediation hint; hints and messages MUST NOT contain credentials, prompt text or full response bodies.
- **FR-003**: Both adapters (Claude, OpenAI-compatible) MUST map 401/403/404/400/429/5xx/529, refusals, malformed bodies and context exhaustion per FR-001; OpenAI-compatible error bodies (`{"error":{"message","type","code"}}`) MUST be read for the kind and a short message.
- **FR-004**: A user-set spend limit (HTTP 400, message beginning "You have reached your specified") MUST map to spend limit, not invalid request.
- **FR-005**: A retry policy MUST define retryable kinds, retry bound (0..5), base delay, cap and jitter; the delay for retry n (0-based) is `retry-after` when given, else `min(cap, base * 2^n)` scaled by a deterministic jitter factor in [1 - j, 1] from a seed.
- **FR-005a**: Jitter MUST be deterministic from a seed (default 0x4D47); the resilient defaults are 2 retries, base 500 ms, cap 8 s, jitter 0.2.
- **FR-006**: Retries MUST run in the single MG-176 budget loop (each retry budget-checked and recorded); the default policy keeps MG-176 behaviour (rate limits only); a provided resilient policy retries rate limited, overloaded, server error, timeout and network.
- **FR-007**: Non-retryable kinds and responses carrying `x-should-retry: false` MUST NOT be retried.
- **FR-008**: Fallback MUST be limited to non-remote providers, MUST NOT follow a cancellation, and MUST produce a visible notice naming the primary failure and the answering provider.
- **FR-009**: The resilience logic MUST be Qt-free (core); only the adapters' HTTP parsing lives in the Qt service layer; historical tests MUST keep passing.

### Key Entities

- **Failure advice**: kind, title, remediation hint, retryable, user action needed (yes/no).
- **Retry policy**: retryable kinds, max retries, base delay, cap, jitter fraction, seed, maximum single wait.
- **Fallback notice**: whether a fallback answered, the primary failure (kind, code), the answering provider name.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the rows in the failure table (at least 16 status/body cases per adapter where applicable) map to the expected kind and retryable flag.
- **SC-002**: Backoff waits match the formula exactly under a fixed seed (0 ms tolerance with a fake clock); no wait exceeds the cap.
- **SC-003**: A remote fallback receives 0 requests in every fallback test.
- **SC-004**: Non-retryable cases make exactly 1 request; retryable cases make at most bound + 1 requests.
- **SC-005**: All pre-existing provider tests (contract, Claude messages, consent, local provider, budget) still pass.

## Assumptions

- Anthropic error semantics (status codes, error types, `x-should-retry`, `retry-after`, SDK backoff of 0.5-8 s, spend-limit and ramp-limit codes) were verified on 2026-11-30 (research.md); the default resilient policy mirrors the documented SDK range (base 500 ms, cap 8 s, 2 retries).
- The Claude "prompt is too long" message text is not quoted in the verified pages; context exhaustion is detected from the documented `model_context_window_exceeded` stop reason and, for 400 errors, from message keywords ("too long", "context window", "context length"); the keyword match is a documented heuristic.
- Non-goals: circuit breakers across sessions, automatic switching to another remote model, persistent retry queues, GUI error dialogs (the hint text is the contract for MG-172's settings UI).
