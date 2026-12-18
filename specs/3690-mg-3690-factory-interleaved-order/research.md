# Research: MG-3690

## R1 Order algorithm
- Decision: a SplitMix64 stream seeded by `order_seed`, with a Fisher-Yates shuffle from the last index down, where
  j = next() % (i + 1). The input is the canonical list: runs in plan order, and each run's cells in pool order.
- Rationale: it is portable and gives the same result on every compiler, because std::shuffle and the distributions
  are implementation-defined. The tiny modulo bias does not matter for order balance.
- Alternatives: std::mt19937 + std::shuffle (not portable across standard libraries); sorting by hash(seed, run, cell)
  (also fine, but the shuffle is simpler to read).

## R2 Driving one cell at a time
- Decision: a new `RunOptions::onlyCell` restricts the work list to that cell when it has no attempt, with jobs 1. The
  interleave calls `runFactory` once per position.
- Rationale: it reuses every gate (consent, usage, PAUSE/STOP, lock, records before send, envelope) unchanged.
- Alternatives: a second scheduler inside `runFactory` across arms (it would duplicate the gate and lock logic per
  run).

## R3 Where the order is pinned
- Decision: `run.json` gets `interleave {name, order_seed, order_sha256, positions}`, passed to `planRun` as a pin
  extension. The plan hash (consent) covers it, and a different pin is refused as `factory.mixed`.
- Rationale: consent approves the exact plan, including its place in the order (owner decision 201).

## R4 Envelope
- Decision: the envelope's free `parameters` object gets `order_seed` and `order_sha256`.
- Rationale: the MG-3679 schema is unchanged, and the envelope hash pins them.

## R5 Halting
- Decision: the first `runFactory` result other than done (or done with nothing sent, when the cell is still open)
  stops the interleave at that position with the run's exit code. Exit 3 (an open cell) does not halt: the next
  position goes on, and the final code is 3.
- Rationale: it matches spec FR-007 and the clarification on uncertain cells.
