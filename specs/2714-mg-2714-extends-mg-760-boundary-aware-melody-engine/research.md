# Research: MG-2714

- **Decision**: keep the default mode. **Rationale**: E17 (registered run, primary measure cadence at boundary) was
  null: estimate 0, interval [0, 0], raw p 1; 0 of 24 songs differed. **Alternative**: flip under a version; rejected,
  the recorded condition is not met.
- **Decision**: record what the engine is told through the compiler's own registry option. **Rationale**: it proves the
  real path. **Alternative**: read the compiler source; rejected, it proves nothing about the values.
- **Covered part AC-2** (duration at the boundary, not only pitch): verified. `core.r6_boundary_melody`, part (a) of
  tests/r6/boundary_melody/boundary_melody_check.cpp, asserts both that the last lead note of a section has a closing
  pitch class and that it ends at the section's last tick.
- **Covered part AC-3** (deterministic, no oracle): verified. Part (b) of the same check compiles twice to identical
  bytes; `governance.r6_boundary_engine_heldout` (tests/r6/boundary_melody/heldout_check.cmake) refuses any use of the
  seam report, cadence classifier, metric registry or key estimator in the engine sources and on the compile path, with
  one planted hit per pattern; `cli.r6_engine_mode_flag` covers the option.

## Split: MG-3822 (parked)

- MG-3822: "Boundary-aware melody as the default engine mode". Scope: default mode of new compiles, under a recorded sound
  rule so that stored songs replay unchanged. Acceptance: "Parked until new evidence supports it (E17 was null) or the
  owner decides: plain generate ends each section on a closing tone; a stored song without the mark replays
  byte-identically; changed goldens listed." Test: `backlog.r8_441.ac01`.
