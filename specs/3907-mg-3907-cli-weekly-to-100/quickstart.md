# Quickstart: MG-3907 validation

Prerequisites: the slot's Ninja Release build (build/windows-msvc-ninja/Release), through the build token.

1. Build: `mg_core_tests`, `mg_qt_tests`, `mg_studio_tests`, `midigenesis`, `midigenesis_ws` (the targets the tests
   use).
2. Run, through the test token, offscreen:
   `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core\.(cli_send_guard|factory_run|proof_d_cases)|cli\.factory|factory\.parallel_processes|test_(claude_cli_studio_route|cli_send_preview|proof_d_cases|factory_ask|cli_route_settings_panel))"`
   (GUI and Qt route tests are registered under their program names, `test_<name>`).
3. Expected: all pass; the guard checks print the 78/79/95/99 sends and the 100 stop; `factory.parallel_processes`
   prints its N and time.
4. Text check: `grep -rn -E "79(\.0)?%" src include docs/cli docs/lab/engineering/proof-d-how-to-test.md` finds no
   weekly stop.

See [contracts/weekly-stop.md](contracts/weekly-stop.md).
