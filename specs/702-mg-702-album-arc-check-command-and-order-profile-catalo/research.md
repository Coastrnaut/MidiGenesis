# Research: MG-702 album arc command

- **Decision**: thin handler over `mg::album::arcBaseline` (MG-695). **Rationale**: one scoring implementation; the
  prompt forbids new scoring code. **Alternatives**: re-implementing enumeration in the CLI (rejected: two code paths).
- **Decision**: freeze by sha256 record plus deviation entries, checked by a cmake -P script with self-tests.
  **Rationale**: same pattern as the MG-756 seam contract (`governance.r6_seam_contract_frozen`), C++/CMake tooling
  rule. **Alternatives**: Python checker (rejected: tooling is C++/CMake).
- **Decision**: only `--order-profile` chooses a profile. **Rationale**: the acceptance line says that without the
  option no arc test runs; a stored profile would silently substitute. **Alternatives**: fall back to the album's
  stored profile (rejected for this command; MG-695's API keeps that fallback for code callers).
- **Decision**: fixtures with planned readings. **Rationale**: known best and worst orders by construction (strictly
  rising energies, steps above the 0.05 margin). **Alternatives**: produced songs (the measured energy mixes plan
  energy, density and velocity, so the best order is not known by construction).
- **Decision**: registered run = `results/E-31|E-32/manifest.json`. **Rationale**: results/README.md layout written by
  the R6-002 runner.
