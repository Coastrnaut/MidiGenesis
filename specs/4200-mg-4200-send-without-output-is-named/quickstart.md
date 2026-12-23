# Quickstart: MG-4200

1. Build `mg_core_tests`, `mg_qt_tests` and `midigenesis_ws` with the preset `agent-ninja-release`.
2. Run `ctest --preset agent-ninja-release -R "^(cli\.factory_cli_route|core\.factory_run)$"`.
3. Planted fault: a stand-in that starts and writes nothing. With the limit set to one second by the test, the run prints the line of
   [contracts/messages.md](contracts/messages.md), and `events.log` holds one `no_output` entry. With the call taken out of the reading loop
   the test fails.
4. The texts and fields: [contracts/messages.md](contracts/messages.md), [data-model.md](data-model.md).
