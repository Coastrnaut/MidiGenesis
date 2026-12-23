# Quickstart: MG-4124

    ctest -R "^(core\.auto_.*|cli\.auto_.*|core\.r6_auto_.*|cli\.r6_auto_.*|core\.r7_auto_trace|cli\.r7_auto_trace|governance\.r6_auto_dependency_direction|governance\.r6_test_honesty)$"

- `cli.auto_novelty_guard`: the offline run of 01_ignition with `--novelty-guard on` lists one row with a novelty number
  (today none); the tie script keeps the repair with the option on and the first song with it off.
- By hand: the two runs of research.md on a built `midigenesis_ws`.
