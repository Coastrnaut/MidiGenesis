# Quickstart: MG-1327

From the slot root:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target whole_song_crossing_check whole_song_bench_check mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_00(41|10)\.ac0"
```

Expected: two `hatched` rows (with and without the overlay), 17 `crossing ... pass` lines for the product renderer, the
plant's lines ending `fail: bench.missing_crossing` with `missing` examples, then `whole_song_crossing_check: OK`. The
MG-1296 rows `backlog.cap_0010.ac01..ac03` still pass unchanged. See [the contract](contracts/crossing-bench.md).
