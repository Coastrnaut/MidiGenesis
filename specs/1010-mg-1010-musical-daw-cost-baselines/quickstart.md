# Quickstart: MG-1010

1. Build `mg_repo_check`, `midigenesis`, `mg_oracle_smf` (agent-ninja-release, through the build token).
2. `mg_repo_check musical-baseline --self-test` → `musical-baseline self-test: OK`.
3. `ctest --preset agent-ninja-release -R "^governance\.r8_musical_baseline"` (through the test token) → both pass.
4. Read `build/.../r8_musical_baseline/a/musical_baseline.tsv`: six `measured` rows, listener scope line, no score; `odd_meter` shows measured meter 7/8, its bars, sections and roles.
5. Modulation, AC05 and AC06: `tests/governance/repo_structure/musical_baseline/status.tsv` shows `not evaluated`; no session is run here.
