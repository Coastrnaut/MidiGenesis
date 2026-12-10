# Research: MG-1083c4

## R1 Planted root
- Decision: tests/harness/plant_root.h `Planted` (bins on), the shared port of plant.py Planted used by MG-1083b/c2.
- Rationale: same fixture registry, analyses, manifest, song and freeze step; FR-006 forbids a second copy.
- Alternatives: hb::PipelineRoot (a different fixture set, pipeline_plant.py's counterpart): rejected, the old test
  used plant.py.

## R2 In-process parts
- Decision: parts b (read_recorded, Context.recorded) and c (call_log_difference) stay Python at the same path, run as
  a subprocess on the planted run folder.
- Rationale: they call run_experiment.py functions that have no CLI; a C++ re-implementation would test the port, not
  the subject. tools/evidence/entries/recorded.h is a separate C++ port with its own tests.
- Alternatives: drop them (loses O10 refusal coverage); test only the C++ port (different subject).

## R3 research.r7_helpers
- Decision: unchanged; census pending MG-1084 (retired with run_experiment.py).
- Rationale: every assertion compares run_experiment.py helpers with the old e02/e43 copies in-process on stats.py.
- Alternatives: a C++ statistics comparison (tests studio stats, already covered by governance.r6_stats_parity).

## R4 Mutants
- Decision: `git clone --shared` of the slot at HEAD into scratch, one literal replaced in the clone's
  scripts/experiments/run_experiment.py and committed there; old: `python -I <clone>/tests/r6/r7/test_recording_step.py`
  (its REPO is the clone); new: `mg_core_tests r7_recording_harness --repo <clone>`.
- Rationale: `mg_evidence equiv run` checks out the root's HEAD in worktrees, so the change must be committed; the clone
  carries the baseline revision; the slot's runner is never touched.
- Alternatives: oracle-export copies (the subject here is the live runner, not the oracle).

## R5 Baseline part
- Decision: kept as is (E35, baseline 3b357b5b, dev inputs, seed 7, timeout 1500 s), call lines compared without seq,
  the chore C37 single difference accepted.
- Rationale: same assertions; paired expected-value mutants prove the verdict and call-line checks.

## R6 Output
- Decision: `FAIL RS-nnn: <msg>` / `FAIL RR-nnn: <msg>` and `r7_recording_step: FAILED (k of n checks)`; pass line
  byte-equal. The residual prints `recording_residual: OK (<r> refusals, <c> call-log cases)` or its FAIL lines, which
  the program relays.
