# MG-1163 divergence notes

- tests/tiers.cmake (MG-1014's file): `mg_tier_entry` now also keeps each entry's DISPOSITION, and the deferred
  `_mg_tiers_apply` writes `<build>/tiers/entries.tsv` (`test<TAB>tier<TAB>disposition`, `-` when none) beside
  `tiers/unavailable.txt`. No label, tier or error changes. Note for MG-1014's owner: the file is read by
  `mg_repo_check test-audit --check --tiers` (FR-005).
- Registration (lead decision, reversible): governance.test_audit_complete and governance.test_audit_selftest are
  registered in their own globbed batch file tests/repo_check/batches/r8-mg1163.cmake instead of
  tests/governance/CMakeLists.txt (tasks T006), so this slot edits no shared registration list (slot-3 owns test CMake
  registration).
- Exit codes are the repo-check table (0 ok, 1 defects, 2 input error), as in the contract; MG-1023 keeps a separate
  table for mg_repo_check.
- T013 (core Release rows) is gate-only: agents never build the core presets (B6).
