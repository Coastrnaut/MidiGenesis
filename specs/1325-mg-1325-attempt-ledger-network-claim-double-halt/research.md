# Research: MG-1325

## Decision 1: the label is written by the tool
- **Decision**: operator says `--network none`; the tool labels it from the presence and content of a capture.
- **Rationale**: the finding was a declared claim read as observed; the writer must not choose the label.

## Decision 2: capture counters
- **Decision**: the in-process counters already used by E15/ne6 (`transport_attempts`, `network_objects`,
  `host_lookups`) in a small JSON object (`mg.evidence.egress_capture/1`).
- **Alternatives**: OS-level packet capture (out of scope; a future capture tool can write the same object).

## Decision 3: halt = spend_refusal
- **Decision**: only `spend_refusal`; a rate limit never switches keys (CLAUDE.md paid-key rule).
