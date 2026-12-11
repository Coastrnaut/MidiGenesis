# Research: MG-1083c5

## R1 Planted roots
- Decision: hb::PipelineRoot for the pipeline roots (E81..E87 with E83 after E81/E82 and E85 after E84; E81 alone),
  cleanroom_common.h `pair`/`bundle`/`replace` for the compare-mode bundles.
- Rationale: the shared ports of pipeline_plant.py and cleanroom_common.py (MG-970); FR-006.
- Alternatives: new planting code (a second copy; rejected).

## R2 Bundle rewrite
- Decision: move `rewrite(src, dst, change, drop)` from cleanroom_planted_diff.cpp into cleanroom_common.h unchanged.
- Rationale: test_cleanroom_planted_diff.PD.rewrite is the old helper the clean-room check used; one copy.

## R3 Oracle side
- Decision: `python -I <launcher> <verb> ...` (launcher from oracle_evidence.py), the commit-mode root gets the oracle
  library (*.py) copied into scripts/experiments and committed, as before; bytecode caches removed before the evidence
  tool runs.

## R4 Comparisons
- Decision: as the old tests: clean-room reports concatenated (json then md), stamp blanked, commit-mode environment
  part blanked; run-all stdout/plan/summary with manifest_sha256 blanked, bundle content entries byte-equal, content
  roots equal; O1 stdout with CRLF folded on the old side.

## R5 Mutants
- Decision: oracle export copies with one literal of evidence.py replaced (clean-room outcome, failed step, run-all
  status, summary outcome, journal reason, an exit code) plus a control; c3's runner pattern.

## R6 Output
- Decision: `FAIL CR-nnn: ...` / `FAIL RA-nnn: ...`, `r7_cleanroom: FAILED (k of n checks)`, `r7_run_all: FAILED (k of n
  checks)`; the check counts equal the old ones (fail-only preconditions not counted).
