# Research: MG-570 Regression and CI

Sources S940..S942 (registered in docs/research/sources.json and source-register.md; note in
docs/round3/research/mg-570-regression-and-ci.md).

## D1 Registered test list from `ctest -N` at the gated commit

- Decision: compare log test names with `ctest --preset <p> -N` output produced from the same commit.
- Rationale: S940 (CTest manual, Run Tests: `-N/--show-only` lists the tests that would run without running them) gives
  the authoritative registered set per preset; configure is enough, so no build is needed.
- Alternatives: count only (misses a swapped test); compare with today's tree (wrong commit); parse CMakeLists
  (incomplete: globbed GUI tests, conditional Python tests).

## D2 Skipped and not-run tests are failures of evidence

- Decision: any `Not Run`, `Skipped`, `Disabled`, `Failed`, `Timeout` line refuses.
- Rationale: S941 (SKIP_RETURN_CODE property): a test exiting with its skip code is marked "Not Run" rather than failed,
  so a 100 % summary can hide skips; constitution V: skipped tests must not count as passes.

## D3 Hosted CI read with `gh run list/view --json`

- Decision: read-only JSON fields `databaseId, headSha, status, conclusion, workflowName, url, jobs`.
- Rationale: S942 (gh run view manual): `--json` exposes these fields and `--log/--log-failed/--job` give the logs; it
  reuses the MG-142 approach (scripts/ci_evidence.py).
- Alternatives: REST calls with tokens in scripts (credential handling); scraping the web UI.

## D4 Offline CTest scope

- Decision: CTest runs the self-test and the offline manifests check only.
- Rationale: CTest must not contact the network (constitution III); `ctest-list` needs a configure (minutes).
