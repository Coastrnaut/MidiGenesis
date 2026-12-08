# Research: MG-972

- **R1 T4 split** — Decision: convert the eight runner tests and the test-list check; keep test_deviation.py (both
  modes) and test_unvalidated_method.py. Rationale: the kept files assert on in-process state of retained Python
  (`run_experiment.deviation_report`, `SECTION_BEGIN/END`, `stats.CALLS`, `stats.VALIDATED_METHODS`,
  `stats.CLUSTER_BOOTSTRAPS`). Alternatives: `python -c` probes from C++ (rejected: embeds Python test code in C++).
- **R2 planting** — Decision: plant in C++ (same files, Index hashes by the test-only sha256 over the entry text rule
  "`## Exx` line to the next `## ` line, trailing newlines removed", same validated-methods document, same overrides and
  git identity), then `freeze.py --write --root` as a subprocess. Alternatives: `plant.py --write-root` as a subprocess
  (rejected: plant.py builds no bin root or evidence record there, and the new test would still depend on Python setup).
- **R3 in-process freeze uses** — `freeze.check(REPO)` -> `freeze.py --check --root REPO` (exit 0 and `frozen: OK`);
  `freeze.write(root)` -> `freeze.py --write --root` (exit 7 expected); `freeze.read_frozen` / `rules_sha256` -> read
  scripts/experiments/frozen.json read-only and hash the LF-normalized rules file with the test-only sha256.
- **R4 error-mode probe** — the old child used CREATE_DEFAULT_ERROR_MODE; the C++ case clears its own error mode
  (`SetErrorMode(0)`) around the probe so children inherit a cleared mode, then restores it.
- **R5 test-list check** — cmake -P with the same regexes; `ctest -N` plain listing instead of `--show-only=json-v1`
  (same names; string(JSON) over thousands of tests is slow).
- **R6 mutation run** — the old harness locates the runner from its own path, so mutations run on a scratch copy of the
  needed repository parts (spec clarification); both sides take the same copy.
