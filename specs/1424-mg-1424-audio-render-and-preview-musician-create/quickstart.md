# Quickstart: tuning tables

```powershell
ctest --preset agent-ninja-release -R "^mgl\.tuning_table\."
midigenesis mgl compile tests/fixtures/mgl/mg1424/edo19.mgl --out edo19.mid
```

Expected: `tuning_table_check realised: OK` with the largest error in cents, `tuning_table_check refused: OK`,
`tuning_table_check same_bytes: OK`. The compile prints the remark about the built-in sound. See
[contracts/tuning.md](contracts/tuning.md) for what the file holds.

## Fail check

To be recorded after implementation: the record is stored but the writer ignores it.
