# Quickstart: expression shaping

Written and compiled; runs in the owner's final test run:

```bash
ctest --preset windows-msvc-release -R "^backlog\.cap_0180\.ac02_expression_shapes_existing_notes$"
```

Expected `expression_shaping_check: OK`. On a fixed 4-bar 4/4 part (melody plus one two-note chord) for all six ids:
same count and pitches in order, positive durations inside the bars, at least one attribute changed, identical twice;
planted failure (the generating strategy) has other pitches or count; a note outside the bars gives
`expr.outside_window`; an unknown id gives `expr.unknown_strategy`; an empty part gives an empty result.
