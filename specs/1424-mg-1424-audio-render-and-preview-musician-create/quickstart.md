# Quickstart: tuning tables

```powershell
ctest --preset agent-ninja-release -R "^mgl\.tuning_table\."
midigenesis mgl compile tests/fixtures/mgl/mg1424/edo19.mgl --out edo19.mid
```

Expected: `tuning_table_check realised: OK` with the largest error in cents, `tuning_table_check refused: OK`,
`tuning_table_check same_bytes: OK`. The compile prints the remark about the built-in sound. See
[contracts/tuning.md](contracts/tuning.md) for what the file holds.

## Fail check

2026-12-21, on c5ab6b5efd with the record stored but ignored by the writer: `mgl.tuning_table.realised` failed ("track 1 key 76 tick 480: 10.526 cents off"). `.refused` and `.no_table_same_bytes` passed, as they should: they do not depend on the writer. Code restored; all three pass.
