# Quickstart: studio CLI core (MG-662)

1. Build: `cmake --preset windows-msvc` then `cmake --build --preset windows-msvc-release -j 8`.
2. In memory: `midigenesis_studio_core studio info --input tests/fixtures/mgl/valid/reference_plan.json --json --clock 2026-01-01T00:00:00Z --seed 7` -> exit 0, envelope with ok true.
3. Realise: `... studio snapshot --input <same> --out out.mid --json` through both hosts -> identical stdout and SMF.
4. Project: `midigenesis_ws create P --title T`; `midigenesis_ws studio do branch.create --project P --params "{\"name\":\"try\",\"kind\":\"draft\",\"from\":\"main\"}" --dry-run --json` -> project file hashes unchanged.
5. Tests: `ctest --preset windows-msvc-release -R "^(core\.r6_studio_|cli\.r6_studio_|cli\.r6_ws_starts_without_qt_path|core\.r6_exit_table_unified)"` -> 9 tests pass.
