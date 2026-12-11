# Research: RP-210

## D1. Rule sources

- Decision: protocol §1-§3 and A1-A8 first; then research rulings for b4 G1-G5 and T2-1..T2-7 by reference (the
  research lead fills the reference; this agent does not read the rulings file); otherwise "b4 default, no ruling".
- Rationale: b4 was written before any outcome and names each open point; the rulings file is outside this agent's
  read scope.
- Alternatives: re-derive rules here (rejected: risks contradicting rulings already made).

## D2. T1 interval

- Decision: method 10 primary label (corrected phi, RP-208), method 8 sensitivity row; z = 1.644854 (90%).
- Rationale: the protocol names method 10; b11/b26 found the first T1 interval was method 8.

## D3. T2 bootstrap

- Decision: b4 T2-6 (Random(20261209), choices(blocks, k=n), estimands in fixed order on shared resamples, nearest-
  rank 5th/95th percentiles; "excludes 0" means both bounds strictly favourable).
- Alternatives: numpy or BCa (rejected: protocol says percentile; standard library keeps it reproducible).

## D4. File trace

- Decision: every figure slot names a released file and field; filled values cite the file sha256 from the T6 release
  record. Not-released files give "not released".

## D5. RT review

- Decision: a non-writer research agent checks a fixed list RT-1..RT-10 in the plan; PASS needs all items.
