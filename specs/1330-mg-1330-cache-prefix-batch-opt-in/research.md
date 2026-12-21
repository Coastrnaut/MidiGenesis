# Research: MG-1330

## Decision 1: where to mark
- **Decision**: the system prompt block and the last tool, the documented breakpoints for a stable prefix in the
  Messages API (tools, then system, are the prefix order).
- **Alternatives**: marking the last user turn (not stable across requests).

## Decision 2: batch decision without a batch sender
- **Decision**: a pure core decision; a future sender must call it. Keeps the id within 3 h and testable offline.

## Decision 3: unknown cost
- **Decision**: refuse `batch.cap_unchecked` when a cost cap is set and the cost is unknown (the AC's fail case is
  "skipping the cap check").
