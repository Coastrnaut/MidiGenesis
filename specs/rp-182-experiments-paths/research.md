# Research: RP-182

## D1 Mapping rule and the three new modules

- **Decision**: existing modules first (`run_experiment.py`, `stats.py`, `corpus.py`, `citations.py`, `freeze.py`);
  per-experiment scripts to `scripts/experiments/eNN/analysis.py`; planned tests to `tests/r6/<area>/`; data files flat
  in `scripts/experiments/` with a prefix naming their module where the old folder name carried meaning. Three new flat
  modules for jobs none of the five covers:
  - `evidence.py`: the evidence pack and paper outputs (old `pipeline/*`, `evidence_build.py`, `reproduce.py`,
    `results_registry.py`, `paper/*` except citations and Holm);
  - `studio.py`: driving the studio CLI from Python (old `studio_client.py`, `studio_api.py`, `operator/*`);
  - `validity.py`: construct-validity, control and fixture generators (old `validity/*`, `critique_statements/*`,
    `theory/make_fixtures.py`, `controls/trivial.py`).
- **Rationale**: owner asked for brief, readable Python in as few files as reasonable; these three jobs have no home in
  the five modules and each would otherwise be 5-8 files.
- **Alternatives**: one module per old folder (8 new files, rejected: too many); everything in the five modules
  (rejected: `run_experiment.py` and `corpus.py` would mix unrelated jobs).

## D2 Paths leaving the experiments folder

- `scripts/r6/bench/` (R6-151): dropped; the bench is `src/cli/studio_bench.cpp` with tests in `tests/r6/bench/`
  (already in the same file list), so no Python file is needed.
- `scripts/r6/mgl/grammar_diff.py` (R6-171): a repository check, so under the owner's C++-first rule it maps to the
  CTest check under `tests/r6/mgl/versions/` (already listed); engineering decides the C++ form at its amendment window.
- `scripts/r6/mgl/mine_diagnostics.py` (R6-172): reads recorded LLM data, so `corpus.py` (the single reader).

## D3 Frozen entries

- **Decision**: no refreeze. Entry text stays; `r6_experiments.py` entry strings are skipped by the rewrite; a dated
  note in the Conventions preamble of `experiments-r6.md` points to the table.
- **Rationale**: preregistration integrity; a path rename does not change any design.

## D4 Dated records and kept strings

Kept: text that records what happened with a date or commit (e.g. port notes in `a13_cpp_tooling.py` naming the
r6 tree as it was), the manifest key `scripts_r6_sha256`, frozen sidecar `written_by` strings, RP-181 report, paper
mismatch record. Each kept occurrence in generated output is listed in the report section of the table.

## D5 Overlap and batches

Several features now share a module (`stats.py`, `evidence.py`, `studio.py`). The validator's batch rule (files in one
batch must not conflict) is the check; a conflict is resolved by the generator's existing batch assignment or recorded
in the table if a feature moves batch.
