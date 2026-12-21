# Quickstart: MG-3807

```text
cmake --build --preset agent-ninja-release --target mg_core_tests midigenesis_studio_core
ctest --preset agent-ninja-release -R "^backlog\.r8_360\.ac0(3|5|6)_"
mg_core_tests originality_error_rates_check measure
```

Expected: three tests pass; `measure` prints the counts per mode and kind.
Regression: the list of MG-3806.

## Fail-check

2026-12-21. One rule was taken out at a time per test, the test was seen to fail, and the source was restored.

| Rule taken out | Test that failed | Its message |
|---|---|---|
| the refusal of a reference that is not approved | ac03 | the screen accepts it |
| the measured count of false hits (0 in place of 10) | ac05 | measured 10 of 100, published 0 |
| the version of the detector | ac06 | the report does not name detector and rates |

## Checks run

2026-12-21, Release, Windows: the three tests pass. `measure` on the 260 planted pairs (100 without a copy, 160 with one):

| Mode | False hits | Misses | Kinds behind them |
|---|---|---|---|
| top | 10 of 100 | 100 of 160 | false: seven shared notes; missed: changed or added notes, other rhythm, inner voice, two tracks |
| all_voice | 82 of 100 | 20 of 160 | false: every kind; missed: two tracks |
| combined | 9 of 100 | 20 of 160 | false: common figures and short passages; missed: added notes |

These are planted synthetic pairs of songs of at most 100 notes, not rates for real music. Longer songs have more hits by
chance (quickstart.md of MG-3806).
`tests/fixtures/r6_screen/golden_screen.json` got added fields only: version, version_source, approval, approved_by and
error_rates.
