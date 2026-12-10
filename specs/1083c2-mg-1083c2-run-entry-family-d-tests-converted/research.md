# Research: MG-1083c2

## R1 Planted root
- Decision: move the MG-1083b port (Env, PlantOpts, Planted, helpers) into tests/harness/plant_root.h, unchanged.
- Rationale: one port (FR-006); c4 and c5 need it too; behaviour proven by the r6_runner_harness cases.
- Alternatives: a second copy in run_harness.cpp (rejected, duplication); calling plant.py (rejected, Python harness).

## R2 Volatile setup lines
- Decision: parse each setup/song.read line, set the hash field to "volatile", re-serialize as json.dumps(rec,
  sort_keys=True) writes it (spaced separators, ensure_ascii; shared helper mgh::pytext::pyDumps).
- Rationale: the route-kind checks (RE-006) search the normalized text for `"kind": "setup"`, so the spacing is part of
  the contract (first implement run: a compact re-serialization lost that substring, RE-006 failed once).
- Alternatives: compact canonical form (rejected by that run).

## R3 Row O5 oracle
- Decision: one `python -I -c` call importing the repository's run_experiment.py, printing wording_problems for every
  listed file as JSON lines.
- Rationale: the old check imported that module; one process keeps the run short.

## R4 Mutants
- Decision: copies of the export with one literal of scripts/experiments/run_experiment.py replaced; MG_R7_ORACLE_RUNNER
  pointed at the copy; old and new harness each run all three cases per copy.
- Rationale: the old side is the only independent input the harnesses read; a mutant there shows whether each
  assertion still detects a difference (pattern of MG-1083b and c1).

## R5 Home folder case
- Decision: HOME and USERPROFILE are set for the child processes of that pair only (RunSpec env), not for the harness.
- Rationale: the old FakeHome set os.environ, which the children inherited; the effect on the runners is identical.
