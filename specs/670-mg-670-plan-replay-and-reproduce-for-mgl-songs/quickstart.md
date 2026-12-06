# Quickstart: replay (MG-670)

```text
midigenesis mgl compile song.mgl --seed 20261203 --out recorded.mid
midigenesis_ws studio reproduce --mgl song.mgl --seed 20261203 --recorded recorded.mid --json   # outcome reproduced
midigenesis_ws studio reproduce --project DIR --json                                             # stored plan
```
Validation: `ctest --preset agent-ninja-release -R "^(cli\.r6_studio_reproduce_mgl|mcp\.r6_plan_replay)"` (2 tests).
