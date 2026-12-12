# Quickstart: MG-1073

From the slot root, through the build and test tokens (CLAUDE.md), with `QT_QPA_PLATFORM=offscreen`:

1. Build Release (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^(test_ab_audition|test_variant_generation_panel|test_candidate_decisions_panel)$" -j 8 --timeout 900`

Expected: all three pass; the variant panel test logs the generator call count 0 for the refused cases and the row
texts with duplicate and difference words; the A/B test logs start bar, release counts, all-notes-off channels from the
mock MIDI port log and the cleared state after cancel. No provider, network or audio device is used.
