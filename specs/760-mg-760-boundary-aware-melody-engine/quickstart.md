# Quickstart: MG-760

1. `ctest --preset agent-ninja-release -R "^(core\.r6_boundary_melody|governance\.r6_boundary_engine_heldout|cli\.r6_engine_mode_flag)$"` -> 3/3 pass.
2. `midigenesis mgl compile tests/r6/boundary_melody/songs/two_sections.mgl --out a.mid --seed 1 --engine-mode boundary-aware`
   and without the flag: the files differ only in the lead track.
3. `midigenesis mgl compile ... --engine-mode loud` exits 2.
