# Research: MG-777 (E14)

- Decision: the grid is mock only (Q1); the product is reached only through `midigenesis_ws studio` (preamble P2,
  prompt step 3). Alternative (call the C++ decorator in a test binary) rejected: E14 asks about the product path.
- Decision: one schedule per fault, fault on call 1. Rationale: a cell is one provider request; later calls (a
  retry) are unscheduled and answer normally, which is what makes the 429 resend observable.
- Decision: 429 with retry_after_ms 0. Rationale: rateLimitOnlyPolicy waits a fixed 1 s and resilient backs off; a
  retry-after above the policy's maximum wait would turn a documented resend into a failure that depends on timing.
- Decision: server_error uses 503. Rationale: the decorator's documented example; both policies retry 429 only
  (resilience.h: only rate limits are auto-resendable), so 5xx ends failed under every policy.
- Decision (reversible): terminal state names follow the decorator's failure_kind values (`timeout`, `rate_limited`,
  `server_error`, `malformed_output`, `refusal`, `truncated_stream`, `uncertain_delivery`); a failed cell's state is
  documented when it equals `failed:<kind>`; an ok cell's state is `ok`. MG-685 states "exit 10 and reports the
  terminal state"; a different spelling on the frozen build is a deviation, not a remap.
- Decision (reversible): command discovery from the catalog instead of a hard-coded command, so the analysis needs no
  change when MG-685 lands; the matched command and options are written into the result.
- Decision: no `null` outcome. Rationale: the entry says "Back to the paper if null: n/a".
- Decision: budget left reserved and RT-C12-2 are reported only when the envelope carries them; they never decide the
  outcome (secondaries).
