# Research: MG-371 Cancellation semantics

Note: `docs/round3/research/mg-371-cancellation-semantics.md`. New sources S685, S686; registered S070 and S680.

## Decision 1: cooperative cancellation with one source and many listeners

- **Decision**: one signal per session run; providers listen by callback, stream consumers by polling, waiting workers
  by an interruptible wait.
- **Rationale**: S685 (Microsoft Learn, Cancellation in Managed Threads) - one requesting object cancels every copy of
  the token in one call; listeners respond by polling, by registered callback (for operations that block, such as a web
  request) or by waiting on a handle; callbacks must be fast; a cancelled token cannot be reset. S686 (cppreference,
  `std::stop_token`, C++20) provides the same model natively (stop source, token, stop callback, interruptible
  `condition_variable_any` waits), so no custom threading primitive is needed.
- **Alternatives**: a bare atomic flag (rejected: no prompt wake-up for waits, no provider callback).

## Decision 2: a cancelled stream is never a result

- **Decision**: stop at the next event; the partial text is display-only; the request is recorded response-incomplete.
- **Rationale**: S070 (Anthropic, Streaming messages) - streams can end with error events or be interrupted, and the
  documented recovery is an explicit continuation request built from the captured partial response, i.e. a new request
  the application decides to make. MidiGenesis records the incomplete outcome (MG-341) and leaves any continuation or
  retry to the person.

## Decision 3: cancellation is a direct, immediate control

- **Rationale**: S680 factor 6 (efficient termination of automated services).
