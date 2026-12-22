# Quickstart: job timing (MG-1326)

Agent part (injected clock and planted files only):

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_evidence mg_evidence_job_timing_test
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_0040\."
```

Expected: `job timing: OK` from each of the three tests:

- ac01: injected delays queue 300 ms, provider 1200 ms, write 50 ms give exactly those fields and job_ms 1550; changing
  only the provider delay changes only provider and job; three calls give span from first send to last answer.
- ac02: no provider timing gives `unavailable` with null provider fields; durations only give `audit_duration`; no call
  gives `none_sent`.
- ac03: planted job-timing.jsonl lines, one per reason, each refused with its reason by `job-timing check`; the honest
  line passes; `show` prints `refused: provider_copied` with no numbers for the copied line.

Operator part (never an agent): `mg_evidence job-timing show --file <run>/job-timing.jsonl` on a real run folder.
