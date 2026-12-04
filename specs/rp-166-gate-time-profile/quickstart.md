# Quickstart: regenerate RP-166 numbers

1. Save CI data (read-only): `gh run list --workflow windows-ci --limit 1000 --json databaseId,headSha,headBranch,event,status,conclusion,createdAt,updatedAt,startedAt,displayTitle > <scratch>/ci_all.json` (the report shows the last 100 and all fetched)
2. For each completed run since 2026-12-01: `gh run view <id> --json jobs > <scratch>/jobs/<id>.json`; for each sampled failed run id: `gh run view <id> --log-failed | grep -E "\((Failed|Timeout|SEGFAULT|Exception)\)|error C[0-9]+|error LNK|fatal error|Error: |tests passed, " > <scratch>/fail/<id>.log`
3. Run: `python -I docs/lab/eng-support/tools/rp166_gate_profile.py --evidence C:/GIT/MidiGenesis/.autonomy/evidence --repo C:/GIT/MidiGenesis --tests-root tests --ci-json <scratch>/ci_all.json --ci-jobs-dir <scratch>/jobs --ci-fail-dir <scratch>/fail > <scratch>/tables.md`
4. Expected: exit 0; tables match those in docs/lab/eng-support/gate-time-profile.md for the same inputs (SC-004). New gates after 2026-12-03 change the numbers; the report states its input cut-off.
5. Check: `git status --short` in C:\GIT\MidiGenesis shows no change caused by this run (SC-005).
