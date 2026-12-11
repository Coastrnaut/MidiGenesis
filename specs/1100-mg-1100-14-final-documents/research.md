# Research: MG-1100

- R1 Volume count. Decision: 8 + 1 reserve. Rationale: MG-1099 count record section 9 leaves exactly 9 slots; the F43
  note's 14 included files counted elsewhere (README, CONTRIBUTING, notices, research files). Alternative: 14 files
  (rejected: total 44 > 39).
- R2 Command check placement. Decision: CMake script run by hand or by the docs CI job. Rationale: CLAUDE.md forbids
  documentation as a CMake target, build step, test-preset step or gate step. Alternative: CTest `docs.*` test
  (rejected for the same reason).
- R3 Engineering build blocks. Decision: run in MG-1052's disposable clean checkout (docs present, since they are the
  subject) with the build token; the read trace for native independence uses MG-1052's docs-absent run.
- R4 Composer digests. Decision: each example prints `sha256` of the exported MIDI; the check recomputes it on the
  candidate. A different digest fails the example, not the whole volume.
- R5 History volume. Decision: one section per round with commit SHAs and ledger id ranges, replacing round folders
  only after MG-1099's waves retire them.
