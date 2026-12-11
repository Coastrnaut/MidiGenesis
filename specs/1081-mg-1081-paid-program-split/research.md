# Research: MG-1081

## R1 Bin-root vs installed package
- Decision: the MG-1012 manifest covers the whole build folder used as bin-root; `mg_real_run` is listed there (the
  freeze must hash it) and has no install rule.
- Alternatives: excluding it from the build folder (rejected: paid runs need it in the bin-root).

## R2 Entry point behaviour
- Decision: reuse the test main's process set-up (error mode, crash handling) through the platform seam so the operator
  sees the same behaviour (0xc0000142 lesson: `SetErrorMode` in launchers).

## R3 Where the target lives
- Decision: beside its library in `tests/qt/CMakeLists.txt` for now (library depends on test support code
  `mg_provider_smoke`); a move to `tools/` is a follow-up.
