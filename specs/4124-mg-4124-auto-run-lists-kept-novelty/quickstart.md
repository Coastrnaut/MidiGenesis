# Quickstart: MG-4124

    ctest -R "^(core\.auto_novelty_guard|cli\.auto_novelty_guard|cli\.auto_regressions_refused|cli\.auto_loop_counts|core\.r6_auto_loop_.*)$"

- `cli.auto_novelty_guard`: the offline run of 01_ignition with `--novelty-guard on` lists one row with a novelty number
  (today none); the tie script keeps the repair with the option on and the first song with it off.
- By hand: the two runs of research.md on a built `midigenesis_ws`.
