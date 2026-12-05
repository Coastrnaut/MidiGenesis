# Quickstart (MG-667)

Prerequisites: Release build of the slot (`cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release`).

1. Named tests: `ctest --preset windows-msvc-release -R "^(core\.r6_registry_report|core\.r6_seed_variance|cli\.r6_studio_analyze_seeds)"`
   -> 3/3 pass.
2. Seed variance by hand (Qt-free host):
   `build/windows-msvc/Release/midigenesis_studio_core.exe studio analyze seeds --spec tests/fixtures/mgl/genres/pop.mgl --n 5 --clock 2026-01-01T00:00:00Z --seed 1 --json`
   -> exit 0; `result.metric_count` = `result.registry_size` (118 at the time of writing); seeds 1..5; output equals
   tests/fixtures/r6_registry_report/analyze_seeds_pop_n5.json. Contract: [contracts/analyze-seeds.md](contracts/analyze-seeds.md).
3. Negative: `--n 0` -> exit 2 `studio.usage.n`; no `--spec` -> exit 2 `studio.usage.spec`.
4. Legacy unchanged: `midigenesis analyze --all tests/fixtures/r6_export/planted.mgproj` equals
   tests/fixtures/r6_registry_report/legacy_analyze_all_planted.json byte for byte.
