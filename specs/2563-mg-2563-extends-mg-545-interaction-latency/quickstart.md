# Quickstart: MG-2563

Build through the token: `--target mg_studio_tests mg_repo_check`.
Run: `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(perf\.interaction_latency_smoke|backlog\.r8_290\.ac0[12]|repo_check\.interaction_latency.*)$"` (offscreen; RUN_SERIAL tests).
Expected: the smoke report is v3, has zoom rows, kind fields, a software backend with undock/redock rows, accelerated "not measured" with its reason under offscreen, parity compared or "not compared" with reason; the checker self-test refuses each planted fixture.
Evidence run (desktop, not in CTest): `interaction_latency_bench --out <file> --runs 3` on the record host.
