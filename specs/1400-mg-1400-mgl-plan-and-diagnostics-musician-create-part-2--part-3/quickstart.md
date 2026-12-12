# Quickstart: theme meter (MG-1400)

1. Write a plan with `METER 3/4` and a theme with `METER 4/4` inside it.
2. `midigenesis mgl compile plan.mgl --seed 1 --out waltz.mid`: each theme bar starts on beat 1.

Test: `ctest -R mgl.theme.remeter_3_4` (run deferred to the final test run).
