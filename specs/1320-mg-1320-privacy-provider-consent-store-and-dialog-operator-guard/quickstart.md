# Quickstart: MG-1320

Prerequisite: an agent Release build (`agent-ninja-release`) of mg_core_tests.

1. `ctest --preset agent-ninja-release -R "^backlog\.cap_0034\.ac0[1-3]_"` → three passes: the register lists every
   consent call site with complete flows (ac01), each planted defect, including the preselected consent in
   `gui.consent_dialog.main_window`, fails with its own code (ac02), review rules hold (ac03).
2. `mg_core_tests consent_entry_points_check list <repo>` → the listing of contracts/consent-entry-points.md with
   `pending: 8 of 8`.
3. Regression: `ctest -R "^(gui\.consent_dialog.*|core\.online_offer_consent_declined)$"` unchanged.
4. Governance: `ctest -R "^governance\.(interface_index|r6_test_honesty)$"` (no new interface; honesty unchanged).

Operator step (not an agent): a person other than the author walks each entry point and records the review.
No step contacts a provider.
