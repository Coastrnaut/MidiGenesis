# Quickstart: MG-1787

1. Build `midigenesis_ws` (agent preset, build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0300\.ac01_refuse_export_format_not_matching_fi$|^cli\.ws_export"`
3. Expected: `ws_export_extension_guard: OK` (17 refused, 5 accepted, planted run judged as failing); `cli.ws_export_compact`
   still passes.
