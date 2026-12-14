# Research: MG-3579

## R1 - Suite shape
- Decision: one program, eight functions named after the refusals; a failing CHECK prints the case name.
- Rationale: FR-001 and the steer's list; one place to read.
- Alternatives: cases spread across the four feature checks (rejected: the steer asks for a named refusal suite).

## R2 - Disconnect and resume without a provider
- Decision: model them on the candidate store (Clarifications), the part that holds staged work between AI turns.
- Rationale: no provider calls are allowed in tests; the store is what a disconnected or resumed run leaves.
