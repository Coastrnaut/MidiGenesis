# Quickstart: No studio option is dropped

1. `midigenesis_ws studio info --input song.mgproj --brnch idea` is refused and proposes `--branch`.
2. `midigenesis_ws studio bench run --iterations 2 --warmup 0 --json` reports 2 iterations (2 is the smallest number the command takes).

The tests are written and not run in this build phase.
