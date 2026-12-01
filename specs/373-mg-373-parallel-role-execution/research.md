# Research: MG-373 Parallel role execution

Source S743 (registered; note `docs/round3/research/mg-373-parallel-role-execution.md`); reused S580 (tool-use pricing), S634 (rebase:
stop on conflicts) and S520 (optimistic offline lock).

## Decision 1: single writer after join

- Decision: workers only compute; the calling thread writes in plan order after all workers joined.
- Rationale: SQLite allows one writer at a time (S743); autocreator section 5 prescribes a single serialized writer.
  Ordering by plan, not completion, makes results reproducible.
- Alternatives: each worker commits its own candidate (rejected: order depends on scheduling; contention).

## Decision 2: every tool-loop turn is a charged call

- Decision: the budget decorator sits under the tool loop, so each turn reserves one call and its worst-case tokens.
- Rationale: tool definitions and prior turns are re-sent with every request and billed as input tokens (S580); a
  multi-turn tool conversation therefore costs one request per turn.
- Alternatives: charge one call per task (rejected: under-counts real requests and tokens).

## Decision 3: merge by footprint, conflicts kept

- Decision: overlapping results are never merged; they are stored as separate candidates for later review.
- Rationale: autocreator section 5 forbids automatic merge of conflicting notes; S634 stops on conflicts.
