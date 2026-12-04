# Contract: gate-time-profile.md and rp166_gate_profile.py

## Script
- Command: `python -I docs/lab/eng-support/tools/rp166_gate_profile.py --evidence C:/GIT/MidiGenesis/.autonomy/evidence --repo C:/GIT/MidiGenesis --tests-root tests [--ci-json <file>] [--ci-jobs-dir <dir>] [--ci-fail-dir <dir>]`
- Reads only; writes Markdown to stdout. Exit 0 on success, 2 if the evidence directory is missing.
- Stdlib only. Deterministic ordering (sort by run_id, then name).

## Report sections (required, in order)
1. Scope and sources
2. Gate step wall time (table: step, runs, median, latest, max, latest source, max source) and trend by round
3. Test time: top 30 Release, top 30 core, serial vs parallel totals
4. RUN_SERIAL tests and cost
5. Flaky candidates (tier A, tier B)
6. CI: conclusions, durations, superseded cancels, failure causes
7. Ranked proposals (>= 5; saving per gate and per day, risk, acceptance criteria, evidence)
8. Limits
Every numeric table row has a source column (path relative to C:\GIT\MidiGenesis, CMake file, or CI run id).
