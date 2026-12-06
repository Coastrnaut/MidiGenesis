# Quickstart: MG-719

From the slot root (build token, Ninja, Release):

1. Build: `cmake --build --preset agent-ninja-release` (through cmake/build_token.cmake).
2. Count: `ctest --preset agent-ninja-release -N -R "^(cli\.r6_bench_smoke|governance\.r6_bench_report_schema)"` gives Total Tests: 2.
3. Run them: expected `r6_bench_smoke_check: OK` and `r6_bench_report_schema_check: OK`; the smoke test prints the
   per-cell medians of the third (merged) invocation.
4. By hand: `midigenesis_ws studio bench run --params "{\"grid\":\"smoke\"}" --out out/bench/inv1.json --json`, twice more
   with `"merge":["out/bench/inv1.json","out/bench/inv2.json"]` on the third run; contract: [contracts/bench.md](contracts/bench.md).
