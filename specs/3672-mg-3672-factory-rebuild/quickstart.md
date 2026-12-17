# Quickstart: MG-3672

1. Build `midigenesis` and `mg_core_tests`.
2. `ctest --preset agent-ninja-release -R "factory_rebuild"`.
3. Expected: `factory_rebuild_check: OK` and `cli.factory_rebuild: OK` (stale MIDI rebuilt and recorded; unchanged rebuild recorded; refusals leave files byte-identical; decision log chained and checked).
