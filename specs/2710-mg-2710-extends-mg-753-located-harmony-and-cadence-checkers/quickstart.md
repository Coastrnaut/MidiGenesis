# Quickstart: MG-2710
`ctest --preset agent-ninja-release -R "^backlog\.r8_437\.ac0[1-3]$|^core\.r6_theory_cadence|^core\.r6_theory_chord_labeller$|^core\.r6_theory_v2_checkers$|^core\.r6_seam_metrics$|^cli\.studio_theory_|^governance\.interface_index$" -j 8`
Manual: `studio theory check --input song.mid --rules cad.type --cadence-definitions 2 --preprocessing pre/1 --audition --json`.
