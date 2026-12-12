# Quickstart: MG-1257

Build (build token, agent-ninja-release), then run `core.r8_auto_regressions_refused`, `cli.r8_auto_regressions_refused`,
`core.r6_auto_anytime_curve`, `cli.r6_auto_run`.

Expected: the breaking-repair run prints regressions_refused per iteration (0 for iteration 0, 1 for each refused
iteration) and `r8_auto_regressions_refused_check: OK`; the CLI check prints `r8_auto_regressions_refused: OK`.
