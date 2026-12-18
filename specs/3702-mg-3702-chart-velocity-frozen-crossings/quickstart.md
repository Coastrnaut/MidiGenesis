# Quickstart: MG-3702

1. Build Release (agent-ninja-release), then run the new test and the acceptance tests through the test token:
   `ctest --preset agent-ninja-release -R "^cli\.chart_(velocity_official|accept|score_batch)$|^core\.experiment_(witness|runner_fixes)" --output-on-failure`
2. Expected:
   - `velocity_official_test: OK` (four planted cases: widened, equal, narrowed, absent);
   - accept_test, score_batch_test and witness_test still pass, with the stamp unchanged.
3. Real-case check (local only, never committed): run the scratch script against
   `C:/GIT/MidiGenesis-tmp/research-r/velterm/scores.json` with scorer-f19.
   Expected: official 0/13 and cap05 5, matching scores.json to 1e-6.
