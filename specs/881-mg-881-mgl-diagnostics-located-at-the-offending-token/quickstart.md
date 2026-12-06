# Quickstart (MG-881)

1. Build Release (agent preset) and run
   `ctest --preset windows-msvc-release -R "^(core\.r6_mgl_diag_registry|core\.r6_mgl_diag_quality|governance\.r6_mgl_diag_registry_fresh|core\.r6_mgl_diag_locators)$"`.
2. Probe one code: `mg_core_tests r6_mgl_diag_quality <repo> --probe mgl.sem.unknown_engine` prints the location of each
   variant; the column equals the engine word.
3. Regenerate the report after a change: `mg_core_tests r6_mgl_diag_quality <repo> --write`.
