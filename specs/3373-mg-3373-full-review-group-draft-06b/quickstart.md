# Quickstart: MG-3373

1. Build through the build token.
2. `ctest --preset agent-ninja-release -R "^(backlog\.mg3373\.|cli\.studio_stats_verdict$)"`.
3. By hand: `midigenesis studio stats verdict --params '{"pairs": []}' --json`. Expect `undefined` / `no_pairs`, effective 0.
