# Contract: ex::shapeExpression

`Result<std::vector<Note>> shapeExpression(const std::string& id, const std::vector<Note>& notes, const StrategyInput& in, RandomStream& rng)`

- Ids: the six ex_* ids; else `expr.unknown_strategy`.
- `in.bars < 1`, or a bar with fewer than two beats: `expr.infeasible`. A note starting before bar `in.startBar` or at or
  after bar `in.startBar + in.bars`: `expr.outside_window`.
- Rules (time order = by start, then pitch, ties by input position):
  - `ex_phrase_crescendo`: velocity = 56 + round(48 (start - phrase start) / phrase length), two-bar phrases.
  - `ex_accent_shaping`: velocity = 60 + 12 metricWeight + 12 when the note is higher than its neighbours in time order.
  - `ex_articulation_contrast`: bars counted from the end alternate legato (duration kept) and staccato (duration
    halved, at least 1).
  - `ex_cadence_ritardando`: in bars b with b % 4 == 3 or the last bar, start and end mapped by ritardandoMap.
  - `ex_rubato_compensation`: one r in {0.1, 0.2, 0.3} drawn per bar; start and end mapped by rubatoMap.
  - `ex_ensemble_timing`: one deviation of +-beat/16 drawn per non-bar-line beat; notes starting on that beat move by it;
    ends kept; no note added.
- Every duration is at least 1 tick. Pitches never change.
