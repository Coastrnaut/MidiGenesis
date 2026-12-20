# Quickstart: MG-1963

1. Build `mg_core_tests` (target mgl_decompile_two_chords_check) and `midigenesis`.
2. `ctest --preset agent-ninja-release -R "mgl.decompile_two_chords|decompile"`: all pass; the new check prints
   `mgl_decompile_two_chords_check: OK`.
