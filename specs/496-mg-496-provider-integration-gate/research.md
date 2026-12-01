# Research: MG-496 Provider integration gate

New sources S793..S794; reused S631 (handle tool calls), S584 (LM Studio tool use), S651 (SQLite atomic commit), S792
(event history, MG-494). Notes: docs/round3/research/mg-496-provider-integration-gate.md.

## R1 - What may a single assistant turn contain, and what must the client bound?

- **Decision**: The gate checks the client-side per-turn bound (`maxToolCallsPerTurn`) and the loop bound, and that all
  results of a turn go back in one user turn.
- **Rationale**: S793 (Claude parallel tool use, "Execution semantics", "Disable parallel tool use"): one response may
  hold several tool_use blocks, the execution order is the client's choice, all results return in one user message, and
  `disable_parallel_tool_use` limits a turn to at most one call - so a bound on calls per turn is the client's job.
  S584 documents the OpenAI-compatible tool calls of the local server.
- **Alternatives**: rely on the provider to limit calls (rejected: not guaranteed for local models).

## R2 - What do mocked provider runs prove?

- **Decision**: Mock runs are protocol evidence (state and behaviour of MidiGenesis), reported separately from model
  evidence; the real smoke is owner-pending.
- **Rationale**: S794 (Fowler, "Test Doubles", "State vs. Behavior Verification"): stubs return canned answers and
  spies record calls; verification concerns the system under test, not the collaborator's real behaviour.
- **Alternatives**: count mock runs as model evidence (rejected: the constitution forbids it).

## R3 - How is "durable outputs survive" shown?

- **Decision**: Fingerprint every durable record before close and after reopen of a real file.
- **Rationale**: S651 (atomic commit) - committed transactions survive; the gate checks the application's records,
  including MG-494 tool-loop records (S792 replay idea).
