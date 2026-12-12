# Quickstart: MG-1256

Build (build token, agent-ninja-release), then:
`ctest --preset agent-ninja-release -R "^(core\.auto_novelty_guard|cli\.auto_novelty_guard|core\.r6_auto_select_.*|cli\.r6_auto_.*)$" --timeout 900`

Expected: `core.auto_novelty_guard` prints the guard-on pick (`better_novelty`, novelty values of both candidates) and
the guard-off pick (`not_better`), then `auto_novelty_guard_check: OK`; `cli.auto_novelty_guard` prints
`auto_novelty_guard: OK`; MG-764/767 checks unchanged.

Manual: `midigenesis_ws studio auto run --project P --provider offline --plan SONG --novelty-guard on --json` and read
`result.archive[*].novelty`.
