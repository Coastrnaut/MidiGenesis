# Research: MG-698

- Decision: property-based generation from the declared schema with seeded shrinking (Claessen and Hughes 2000,
  QuickCheck, doi:10.1145/351240.351266); mutation classes as in the fuzzing survey (Manes et al. 2021,
  doi:10.1109/TSE.2019.2946563); malformed bytes as in Miller et al. 1990 (doi:10.1145/96267.96279).
- Decision: an independent oracle from the keyword definitions. Alternative: compare the two product paths with each
  other (rejected: shared mistakes would agree).
- Decision: C++ oracle. Alternative: Python `python -I` oracle (rejected: project rule, Python only for experiments).
- Decision: recording handlers. Alternative: run the real handlers (rejected: side effects and output checks would mask
  the input decision).
