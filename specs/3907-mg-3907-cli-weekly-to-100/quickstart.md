# Quickstart: MG-3907 validation

Prerequisites: the slot's Ninja Release build (build/windows-msvc-ninja/Release), through the build token.

1. Build: `mg_core_tests`, `mg_qt_tests`, `midigenesis`, `midigenesis_ws`, `midigenesis_studio` (the targets the tests
   use).
2. Run, through the test token, offscreen:
   `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core\.(cli_send_guard|factory_run)|cli\.factory|factory\.parallel_processes|qt\.claude_cli|gui\.(proof_d|factory_ask|cli_send_preview|cli_route))"`
3. Expected: all pass; the guard checks print the 78/79/95/99 sends and the 100 stop; `factory.parallel_processes`
   prints its N and time.
4. Text check: `grep -rn -E "79(\.0)?%" src include docs/cli docs/lab/engineering/proof-d-how-to-test.md` finds no
   weekly stop.

See [contracts/weekly-stop.md](contracts/weekly-stop.md).
