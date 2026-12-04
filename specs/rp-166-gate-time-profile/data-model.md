# Data model: RP-166

- **GateRun**: feature, run_id (UTC timestamp), source_revision, manifest path, steps[]. Round bucket from run_id: R1-2 < 20261130T120000Z <= R3 < 20261202T000000Z <= R4/5.
- **GateStep**: name, exit_code, duration_s, log path. Validation: duration_s numeric >= 0; reused (resumed) steps are counted once.
- **CtestLog**: path, run (GateRun or ad-hoc), tests[], real_total_s, is_full (>= 500 tests), suite (release | core).
- **TestResult**: index, name, status (Passed | Failed | Timeout | Not Run | Exception), seconds.
- **SerialTest**: name, CMake file, seconds (from latest full log, or "not in log").
- **FlakyCandidate**: test, failing log, passing log, revision_a, revision_b, tier (A same revision | B differing, test not touched).
- **CiRun**: id, head_sha, branch, event, status, conclusion, created, updated, duration_s = updated - started; superseded flag; failure cause category (compile | test:<name> | infra | timeout | other).
- **Proposal**: rank, title, saving_min_per_gate, saving_min_per_day, risk, acceptance criteria[], evidence refs[].
