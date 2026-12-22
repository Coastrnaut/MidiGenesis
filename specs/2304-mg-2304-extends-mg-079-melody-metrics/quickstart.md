# Quickstart: MG-2304

Build the agent preset, then run:

```text
ctest --preset agent-ninja-release -R "^backlog\.r8_031\.ac0[1-3]$|^cli\.r6_studio_screen$|^cli\.r6_studio_plan$|^core\.mgl_theme_follow$|^governance\.interface_index$"
```

Expected: ac01 shows a lower `melody.stepwise_ratio` after the steps-to-leaps edit with seed 7 and all deltas 0 for an
unchanged plan; ac02 prints equal motif recurrence for the transposed progression; ac03 shows a hit on all tracks,
clear on `--tracks Lead`, and the refusal codes. The existing screen and plan tests stay green, unchanged.
