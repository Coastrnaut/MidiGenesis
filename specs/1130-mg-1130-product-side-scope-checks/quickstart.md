# Quickstart: MG-1130

1. Build `mg_evidence`, `mg_kit_hex2bin`, `mg_oracle_lock`, `mg_oracle_smf`, `mg_oracle_theory` (only these targets).
2. `ctest --preset agent-ninja-release -R "^(evidence\.r8_kit_ver_.*|oracle\.lock_contract|evidence\.r8_kit_ctl_.*|governance\.oracle_independence)$"`.
3. Expect: `r8_kit_ver_check` with the typed S-2 values and the new refusal and per-kind rows; `oracle.lock_contract`
   product line with 0 divergences and the new fields compared (G21 included); controls unchanged.
