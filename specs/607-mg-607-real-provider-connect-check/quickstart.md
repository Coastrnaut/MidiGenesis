# Quickstart: MG-607

Mock validation (only loopback mocks, no provider):
`ctest --preset windows-msvc-release -R test_real_validation_connect` - all cases pass; every result is labelled mock.

Real run (lead only, owner-approved): follow docs/round4/real-connect-check.md (Qwen first, then Claude); the evidence
lands in `.autonomy/evidence/MG-607/`.
