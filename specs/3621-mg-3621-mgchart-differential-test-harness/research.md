# Research: MG-3621

## R1 Mutation strategy
- Decision: seeded byte/line mutations of two committed charts (13 kinds), 24 per fixture.
- Rationale: deterministic, non-musical, and covers truncation, encoding and token damage.
- Alternatives: grammar-aware fuzzing (rejected: heavier, and F14 asks for malformed input).

## R2 Legs and comparison
- Decision: canonical JSON of each leg's check result; any error form is a disagreement.
- Rationale: one representation for native, CLI and MCP; errors cannot agree by accident.

## R3 Minimization and records
- Decision: greedy line-chunk then byte-halving reduction with a 60-run budget; record with seed, pin and input.
- Rationale: small, independently replayable reproducers (F14 "reproduce each failure independently").

## R4 Fault injection
- Decision: wrap atomic write, replace and copy to raise at call n (1..7); cancellation via the pre-switch check hook.
- Rationale: covers every durable boundary of a publish without touching real titles.

## R5 Record round trip (clarification 2026-12-17)
- Decision: save the original funk case as a record in the run's temporary folder and replay it every run.
- Rationale: no committed failure exists, so otherwise the replay path is never exercised.
