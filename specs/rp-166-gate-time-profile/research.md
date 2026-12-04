# Research: RP-166 decisions

1. **Gate source**
   - Decision: run-gates.ps1 manifests (`.autonomy/evidence/<feature>/<run>/manifest.json`), which record `duration_s`, `exit_code`, `source_revision` per step (scripts/run-gates.ps1 lines 91-101).
   - Rationale: the only timed, hashed record of every lead gate.
   - Alternatives: `.autonomy/logs/*.log` (Round 1 only, untimed); gate-console.log / native-gates.log (free text, older rounds) — used only as ad-hoc flaky evidence.

2. **Per-test time**
   - Decision: parse ctest lines `N/M Test #K: name ..... Passed|***Failed|... X sec` and `Total Test time (real) = X sec`.
   - Rationale: ctest prints both per-test and wall time; sum of per-test seconds = serial cost.
   - Alternatives: CTest XML (`-T Test`) — not produced by the gate.

3. **Full suite definition**
   - Decision: a log with at least 500 test lines is a full Release suite; core logs are those from steps named core-test*.
   - Alternatives: preset name matching only — misses renamed logs.

4. **RUN_SERIAL discovery**
   - Decision: grep `RUN_SERIAL` in tests/**/CMakeLists.txt and *.cmake in this worktree; map to test names via the enclosing `set_tests_properties(...)` or `set_property(TEST ...)` text.
   - Alternatives: `ctest --show-only=json-v1` — needs a build tree and would run a tool in the shared checkout; rejected.

5. **Flaky tiers**
   - Decision: tier A same revision fail then pass; tier B different revisions and `git diff --name-only a b` has no path containing the test's base name (read-only git against the shared object store).

6. **CI source**
   - Decision: `gh run list --workflow windows-ci --limit 100 --json databaseId,headSha,headBranch,event,status,conclusion,createdAt,updatedAt,startedAt,displayTitle` saved to the scratchpad; failures via `gh run view <id> --log-failed`, tail scanned for error patterns.
   - Superseded: cancelled run where a later run on the same branch was created before the cancelled run's updatedAt.

7. **Gates per day**
   - Decision: count manifests containing a test-release step, by UTC date, over 2026-12-01..03; savings per day = saving per gate x that count.
