# Quickstart: MG-2695

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_tests midigenesis` (through the build token).
2. `printf 'MGL 1\nKEY D_NOSUCHMODE\n' > k.mgl; midigenesis mgl validate k.mgl` shows
   `mgl.sem.unknown_scale ... unknown scale 'nosuchmode' in KEY D_NOSUCHMODE`.
3. `ctest --preset agent-ninja-release -R "^(backlog\.r8_422\.|core\.r6_mgl_diag_|governance\.r6_mgl_diag_registry_fresh|.*fixit)"`
   passes; the census lists Q3 1.000 for the thirteen codes.
4. Regenerate goldens: `mg_core_tests r6_mgl_diag_quality <root> --write`,
   `mg_core_tests r6_mgl_diag_registry_fresh <root> --write` (then copy the printed digest into resources/MANIFEST.json).
