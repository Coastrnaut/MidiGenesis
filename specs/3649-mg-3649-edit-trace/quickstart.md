# Quickstart: MG-3649

1. Build Release `midigenesis` and `mg_core_tests` (through the build token).
2. `ctest -R "^core\.edit_trace|^cli\.chart_edit_trace$"`: planted kinds, determinism, id resolution, CLI results.
3. `ctest -R "^cli\.chart|^mcp\.chart_cli_parity$|^cli\.chart_accept$"`: existing chart and review tests stay green.
4. By hand: `midigenesis chart-extract` a funk-002 bass section, morph it with explicit changes, and read
   `edit_trace.occurrences`. Each `midi_before` id appears in `midigenesis events` of the before MIDI.
