# Quickstart: MG-2674

Build `mg_core_tests`, then `ctest --preset agent-ninja-release -R "^(core\.album_motif_map_exact_sites|core\.r6_album_motif_(map|chance))$"`.
Expected: all pass; the new test prints the planted sites and `album_motif_exact_check: OK`.
