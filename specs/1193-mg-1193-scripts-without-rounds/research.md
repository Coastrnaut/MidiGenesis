# Research: scripts/ without rounds

Measured read-only on `c034e1d7c`.

## R1 - Pinned files

- `scripts/experiments/theory_reference/` (both files): frozen by a sha256 list checked by
  `governance.r6_theory_reference_frozen` ("theory reference frozen: OK"). Pinned: untouched (`hash-pinned`).
- `scripts/experiments/frozen.json` and `scripts/experiments/multiplicity_registry.json`: registration paths
  (`registration`).
- The other JSON files (`corpus_sources.json`, `critique_templates.json`, `evidence_registry.json`,
  `holdout_attributes.json`, `prompt_attributes.json`, `studio_volatile.json`, `validated_methods.json`): data read by
  scripts and checks; untouched (`persisted`).
- Search for the rest: for each remaining file, its git blob hash, its sha256 and its path followed by a hash are
  searched in committed files outside `scripts/` (holdout paths pruned) and in run manifests of the results checkout
  when present. A sample (`e01/analysis.py`, `stats.py`, `run_experiment.py`) found no hit. Hits become `hash-pinned`.

Decision: pin first, then edit only unpinned Python and `scripts/README.md`. Alternatives considered: rewording
pinned files and re-pinning (rejected: rewrites frozen records).

## R2 - Line kinds

| Kind | Example | Decision |
|---|---|---|
| Round history in comments and docstrings | "Round 6 ...", "(Round 7 HC)" | dropped or reworded |
| Plan id beside an MG id | "MG-664 (R6-220)" | plan id dropped |
| Plan id alone | "R6-211" | kept as `plan-id` |
| Plan id written into an output | result rows | kept, `persisted` |
| Dated path | `docs/lab/engineering/rounds/round6/...`, `docs/lab/round6/experiments-r6.md` | kept, `dated-path` (MG-1195) or `registration` |
| Test name | `r6_stats_parity` | kept, `test-name` (MG-1165) |
| Fixture path | `tests/fixtures/r6/...` | kept, `fixture-path` (MG-1187) |
| Run folder | `out/r6-operator`, `out/r6-holdout` | kept, `persisted` |
| Help text matched by a test | usage lines | kept, `persisted` |

## R3 - Proof of no behaviour change

1. Parsed-code comparison: for each changed `.py` file, parse before and after, remove docstrings, and compare the
   dumped trees; they must be equal (a comment or docstring-only change). Any difference refuses the file.
2. Dev-fixture outputs: every test that runs a script in `scripts/` (registered names found with `ctest -N` and the
   CMake files that name `scripts/experiments`) runs before and after; output hashes recorded.
3. Help text: `--help` of each entry script captured before and after; differences only in reworded lines.
