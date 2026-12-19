# Research: MG-1599

- Decision: effective range order override > tuning > usual, using theory::roleRangeInSong (MG-3547/3549) for tuning and
  usual. Rationale: the same ranges generation and checks use. Alternative: instruments() only (rejected: ignores tuning).
- Decision: the example outputs are a stored table in the product, one per runnable role, checked by the test to cover
  every runnable role. Alternative: generate examples from a provider (rejected: no provider calls).
- Decision: the graph difference compares task keys and prerequisite lists; role and kind changes count as changed.
