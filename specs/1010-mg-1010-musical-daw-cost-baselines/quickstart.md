# Quickstart: MG-1010

1. Build `mg_repo_check`, `midigenesis`, `mg_oracle_smf` (agent-ninja-release, through the build token).
2. `mg_repo_check musical-baseline --self-test` → `musical-baseline self-test: OK`.
3. `ctest --preset agent-ninja-release -R "^governance\.r8_musical_baseline"` (through the test token) → both pass.
4. Read `build/.../r8_musical_baseline/a/musical_baseline.tsv`: five `measured` rows, listener scope line, no score.
5. AC05 and AC06: `tests/governance/r8/musical_baseline/status.tsv` shows `not evaluated`; no session is run here.
