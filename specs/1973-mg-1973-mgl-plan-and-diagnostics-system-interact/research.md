# Research: MG-1973

- Transition = engine with registry category `transition` (src/generators/catalog.cpp `riser_build`; the strategies
  added by src/generators/transition_generation.cpp). The compile's boundary-aware transition step (compiler.cpp ~866)
  applies to such cells; it is not a separate plan construct.
- Decision: read-only CLI check over parsed plans, no compile. Rationale: AC asks for a report; compiling 1,000 plans is
  slow and could fail for unrelated reasons. Alternative rejected: song flag (flags read the compiled song, which carries
  no engine ids) and lint rule (lint has only Error/Warning, and the AC forbids a failure or warning).
- Decision: planner placement split out. Rationale: changes prompt hashes of new AI requests used by experiment arms.
