# Quickstart: Song factory panel (MG-3661)

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_tests test_factory_panel` (through the token).
2. Core: `ctest --preset agent-ninja-release -R core.factory_songs` lists planted song folders and picks.
3. Panel: `ctest --preset agent-ninja-release -R test_factory_panel` (offscreen, mock route only):
   - build a pool of 5 (seed 7): saved bytes equal `midigenesis factory pool` output;
   - prompt for brief 1 equals `midigenesis factory prompt` output;
   - plan 6 mock cells, Start without approval → `consent.required`; approve, Start → table ends with the mock states;
   - Pause/Stop write the flags; Rerun on a held cell makes attempt 2 of that cell only;
   - arm route `cli` with a mock-only resolver → `factory.route_unavailable`, nothing started;
   - Songs: planted records list their states; add a listening note → one listen event, notes show it; record a
     decision → decisions.jsonl checks clean.
4. Regression: `ctest -R "factory|cli_send_preview"`.
