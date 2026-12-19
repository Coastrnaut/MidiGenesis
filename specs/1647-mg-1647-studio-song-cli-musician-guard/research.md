# Research: expectation explanation

- Decision: the model's inputs are a named struct with a name list declared beside `breakdown()`; the explanation reads
  values only through that struct. Rationale: the explanation cannot name a field the model does not receive.
  Alternatives: a hand-written list in the command (rejected: drifts, the exact failure of the acceptance).
- Decision: prove "only model inputs" two ways: the names equal the declared list, and planted changes to everything else
  leave the bytes unchanged. Rationale: a name check alone could not catch a model that secretly reads another field.
- Decision: melody = the highest note at each start time of the chosen track. Rationale: the model scores a single line.
- Existing model: MG-225 `breakdown(p2, p1, c)` reads only three pitches (proximity, registral direction, intervallic
  difference, registral return), weights 0.4/0.25/0.2/0.15.
