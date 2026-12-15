# Quickstart: MG-3592

Offline (no provider calls):
1. Build Release via the build token.
2. `ctest --preset agent-ninja-release -R "core.proof_d_cases|gui.proof_d_cases|cli.proof_d_record"`.
3. Expected: `proof_d: 24/24 cases, round_trip: 2/2, real_calls: 0`.

Live (only after the pinned gate is green and the PM GO is recorded): follow
docs/lab/engineering/reports/proof-d-protocol.md; the person makes the four sends in the studio GUI; then run
`studio proof-d record` and commit only the summary and hashes.
