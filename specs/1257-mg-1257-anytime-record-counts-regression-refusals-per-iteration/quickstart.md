# Quickstart: MG-1257

Build (build token, agent-ninja-release), then run `core.auto_regressions_refused`, `cli.auto_regressions_refused`,
`core.r6_auto_anytime_curve`, `cli.r6_auto_run`.

Expected: the breaking-repair run prints regressions_refused per iteration (0 for iteration 0, 1 for each refused
iteration) and `auto_regressions_refused_check: OK`; the CLI check prints `auto_regressions_refused: OK`.
