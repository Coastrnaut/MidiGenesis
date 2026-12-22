# Resume MG-3844 (and MG-3845)

1. Build mg_core_tests with song.cpp still unpatched; run `mg_core_tests theme_entry_energy_check` and keep the
   "song <id> earlier=... default=..." lines (both routes equal before the change = the old hashes).
2. Apply the scratch patch (slot7-theme/patch_song.py) to src/generators/song.cpp, add <cstdio>/<cstdlib>, then
   `cmake --preset windows-msvc-ninja` (MG-3845 added a test), rebuild, and run core.mg3844_theme_entry_energy and
   core.genre_profiles.blocks_and_energy_entry, then the song, genre, preset, package and golden tests. Write old and new
   hashes to evidence.md, then speckit-implement and speckit-converge, then delete this file.
3. MG-3845: run core.mg3845_theme_fragment_minimum, set kV1ReportSha256 from the printed v1 hash (the v1 code path is
   unchanged), set kV1FragmentHits if it isn't 15, regenerate the interface index, then implement/converge.
