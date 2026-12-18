# Quickstart: MG-3700

1. Release build (agent preset).
2. `ctest --preset agent-ninja-release -R "cli.compose_locked|full_song|compose_route|compose_title|compose_empty|end_user_cli|journeys|honesty"`.
3. `cli.compose_locked` prints `cli.compose_locked: OK`: the workbench fixture refuses with exit 7, `ws.service.locked`,
   "bar 2" and "Am" in the message, and the same history before and after; a lock-free song composes (exit 0); the
   planted old message fails the message check.
By hand: `midigenesis_ws import tests/fixtures/mgl/workbench/plan.mgl --into SONG` then `midigenesis_ws compose SONG`.
