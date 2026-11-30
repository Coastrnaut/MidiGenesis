# Quickstart: MG-181 Actual provider smoke

1. Build and test (mocks only):
   `cmake --build --preset windows-msvc-release` then `ctest --preset windows-msvc-release -R provider_smoke`.
   Expected: the guard-rail tests pass and the mock server sees no request beyond the scope.
2. Start LM Studio with `qwen/qwen3.8-27b` loaded on 127.0.0.1:1234 (owner step).
3. Run once (owner-approved scope):
   `build/windows-msvc/tests/Release/provider_smoke.exe --key-file <repo>/claude-api.txt --out-root .autonomy/evidence/MG-181/real-smoke --revision <sha>`
4. Inspect `evidence.json` and `summary.md`: listed model ids, response model, request ids, usage, stop reasons,
   outcome, plan/MIDI SHA-256, cost line, conformance table, owner approvals, key-material scan "clean".
5. Do not run it again: the approval covers one run.
