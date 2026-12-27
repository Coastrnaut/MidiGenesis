# Quickstart: check --wait-for-reset (MG-3910)

Planted checks (no real Claude Code, model or network):

```text
cmake --build --preset agent-ninja-release --target mg_core_tests mg_qt_tests midigenesis_ws midigenesis
ctest --preset agent-ninja-release -R "^(core|cli)\.factory_reset_wait$"
```

Expected: both pass. The first covers every row of [the contract](contracts/wait-for-reset.md) with a planted clock; the
second runs `midigenesis_ws` over the fake Claude program: a weekly 100% report, a waiting status, a changed report, and
the unsent cells sent once. The first also plants reports without figures: the run stays paused, counts them in
`waiting.figures_missing` and asks again (FR-015).

For a person, on a consented run:

```text
midigenesis_ws factory run --arm ARM.json --pool POOL.json --run DIR --auto-usage --wait-for-reset --detach
midigenesis_ws factory status --run DIR
midigenesis_ws factory stop --run DIR
```

`status` shows `paused`, the code, the next poll and the latest end while the run waits. See
[data-model.md](data-model.md) for the fields.
