# Quickstart: MG-3749

```
midigenesis chart-extract tests/fixtures/chart/funk-002.mgchart --dialect funk --section 1 --lane CLAV   # exit 5 straddle
midigenesis chart-extract tests/fixtures/chart/funk-002.mgchart --dialect funk --section 1 --lane NOPE   # exit 2
midigenesis analyze song.mid --weights nosuch                                                              # exit 2
```
Automated: `ctest -R cli.exit_codes`. See [contracts/exit-codes.md](contracts/exit-codes.md).
