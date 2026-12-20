# Quickstart: Cross-platform MIDI hashes (MG-1733)

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_tests` (through the build token).
2. Run: `ctest --preset agent-ninja-release -R "^(core\.r7_note_identity|core\.note_identity_receipts|backlog\.cap_0270\.ac04_same_midi_hashes_three_platforms)$"`.
3. Expect: `r7_note_identity_check: OK (20 cells, 60 pins, planted change caught)` twice and the receipt self-test OK.
4. Negative (once, reverted): change one `~smf` pin; the check fails naming that cell and `smf`.
5. Cross-platform: the Linux CI identity step and the macOS core job run the backlog test on the merged commit.
