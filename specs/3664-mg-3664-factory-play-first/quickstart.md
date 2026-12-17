# Quickstart: MG-3664

1. Build `midigenesis` and `mg_core_tests` (through the build token).
2. `ctest --preset agent-ninja-release -R "core\.factory_picks|cli\.factory_pick"`. Expected: pass.
3. The core test plants 30 dev songs (some held, failed or tampered), picks 5, checks the pinned cells, picks again and checks that `earlier picks/1` holds the first set and that no file was deleted.
