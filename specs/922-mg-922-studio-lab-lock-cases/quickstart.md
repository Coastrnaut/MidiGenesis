# Quickstart: MG-922

Build (slot): the agent-ninja-release preset through the build token. Then:

```sh
ctest --preset agent-ninja-release -R "^(core|cli)\.r7_(lock_cases|auto_trace)$" --timeout 900
midigenesis_ws studio lab lock-cases --mode e60 --json          # 120 cases, equal to scripts/experiments/e60/cases.json
midigenesis_ws import tests/fixtures/mgl/genres/pop.mgl --into WORK/p --json
midigenesis_ws studio auto run --project WORK/p --provider offline --plan tests/fixtures/mgl/genres/pop.mgl --arm loop --seed 1 --json
midigenesis_ws studio auto log --project WORK/p --run 1 --trace --json   # result.trace: evaluations, trace, anytime_auc, stop_at
```

Expected: exit 0; the case document equals the committed cases.json; the trace's evaluations are the log's check
steps. Equivalence: `python -I <scratch>/slot8-equiv922.py ROOT WS write|compare WORK` (see equivalence.md).
