# Data Model: Expression strategies shape the notes of an existing part

- Input: notes (any order), `StrategyInput` (context, startBar, bars), stream.
- Output: notes in input order; for each note only `velocity`, `start`, `duration`, `articulation` may change; `pitch`,
  `id`, `channel` and every other field are copied.
