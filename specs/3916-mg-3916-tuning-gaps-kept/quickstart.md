# Quickstart: MG-3916

1. Build mg_core_tests through the build token (`--target mg_core_tests`, -j 5).
2. Run `ctest --preset agent-ninja-release -R "^backlog\.cap_0501\.ac01_"` through the test token.
3. Expected: `tuning_gap_kept_check: OK`. The test reads the file back and computes each note's sounding pitch from the channel
   bend and any key tuning in force. With key tuning switched off in the product, it fails naming the out-of-tune notes.
4. Also run `^(midi\.|export\.|backlog\.cap_0173\.|backlog\.cap_0502\.)` and the tuning tests (`tuning`) to see other bytes
   unchanged.
