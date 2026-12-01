# Research: MG-511 Comparison journey

Full note: docs/round3/research/mg-511-comparison-journey.md (source S906).

- **Decision**: the person keeps every decision while automation produces many candidates; the journey asserts that only
  the person's acceptance changes main. **Rationale**: high human control with high automation (S906). **Alternatives**:
  automatic promotion of the best-ranked candidate (rejected).
- **Decision**: verify the journey on a real SQLite file with a full close/reopen and a read-only reopen. **Rationale**:
  autocreator section 5 requires restart without transcripts and no network on reopen. **Alternatives**: memory store only
  (does not exercise file durability).
- **Decision**: A/B is checked as a plan (same tick) without audio playback claims. **Rationale**: no listening evidence may
  be fabricated; MG-500's own tests cover the transport. **Alternatives**: render and compare audio (no listening value).
