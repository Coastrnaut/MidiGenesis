# Quickstart: MG-2370

```text
ctest --preset agent-ninja-release -R "^backlog\.r8_097\.ac0[12]$|^core\.mgl_theme_follow$|^test_orch_melody$|^mgl\.|^governance\.interface_index$"
```

Expected: ac01 prints the chorus shifted by +5 and the verse unchanged, the theme and phrase counts equal, the
round-trip equal, and the FRAGMENT refusal located at the override; ac02 shows the label on all four kinds, the score
formula and the planted ranking pair. Existing MGL and melody tests unchanged.
