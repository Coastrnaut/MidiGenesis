# Quickstart: MG-3595 validation

1. Build: `cmake --build --preset agent-ninja-release` (through the build token).
2. Run the feature tests:

   ```text
   ctest --preset agent-ninja-release -R "chart_refresh|chart_trace|chart_from_score"
   ```

   - Expected: all pass.
   - The traces add up, two children of one source are told apart, no edit gives `unchanged` with the saved bytes, and
     each acceptance variant gives its delta or its refusal.
   - Core, CLI and MCP give the same bytes.
3. Check that no output changed: run `ctest -R "chart_"` (every MG-3570..3574 golden and the F1/F5 tests).
4. Corpus development run (not registered):
   - Run `mg_chart_refresh_check corpus <industrial.tsv> <funk.tsv> <out dir>`, with the inputs in
     C:/GIT/MidiGenesis-tmp/parity/proof-A-results-v2.
   - It reports per dialect: imported, unchanged, delta reproduced, refused (with codes), trace collisions and the
     slowest song.
