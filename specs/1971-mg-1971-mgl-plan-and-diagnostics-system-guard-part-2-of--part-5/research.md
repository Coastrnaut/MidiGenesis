# Research: MG-1971

- Existing behaviour (read in code): `checkParamValue` (src/generators/engines/math_engines.cpp) refuses fractions for
  `integer` params (`registry.param_integer`, mapped to `params.integer` by `checkStrategyParam`); the MGL validator
  refuses with `mgl.sem.param_integer` on track params (semantic.cpp) and section override params (arrangement.cpp), and
  warns `mgl.sem.param_truncated` for `truncated` params (mismatch item 15).
- Decision: prove all paths with one test; find unmarked rounding by probing. Rationale: the AC's failure ("2.7 is
  truncated to 2 without a message") can now happen only where a ParamSpec lacks a mark. Alternative rejected: reading
  engine code for floor calls (not testable, misses indirect rounding).
- Decision: new marks default to `truncated` (warning). Rationale: marking `integer` would refuse plans that were valid.
- Probe identity: notes compared by (start, duration, pitch, velocity) of the strategy's output.
