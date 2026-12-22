# Quickstart: MG-1606

1. Build Release (slot), then `ctest --preset agent-ninja-release -R "^backlog\.cap_0221\.ac01_separate_format_0_midi_import_track$"`: passes,
   output `song_open_check: format0_split OK`.
2. Run the import area: `ctest --preset agent-ninja-release -R "^(backlog\.cap_0220|backlog\.cap_0593|backlog\.cap_0236|backlog\.mg_3525|backlog\.mg_1604|core\.midi)"`:
   all pass (no score or existing report change).
