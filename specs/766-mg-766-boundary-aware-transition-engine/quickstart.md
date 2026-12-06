# Quickstart: MG-766

1. Count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_boundary_transitions|cli\.r6_engine_mode_transition|governance\.r6_boundary_transition_heldout)$"` -> Total Tests: 3; run them -> 3/3 pass.
2. `midigenesis mgl compile tests/r6/boundary_transitions/songs/pickup_lead.mgl --out a.mid --seed 1 --engine-mode boundary-aware`
   and without the flag: the files differ only in the transition track (contract boundary-transition.md).
3. `midigenesis mgl compile ... --engine-mode transitions` exits 2.
4. Regression: `core.r6_boundary_melody`, `governance.r6_boundary_engine_heldout`, `governance.r6_seam_contract_frozen` stay green.
