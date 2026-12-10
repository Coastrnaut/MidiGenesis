# Quickstart: MG-1124 validation (own build tree)

1. `ctest -R "^governance\.ledger_registration_fold$"` -> 3 planted cases behave (1 pass, 2 fail as expected).
2. `ctest -R "^(evidence\.r7_freeze|governance\.r7_freeze_parity)$"` and the album-arc and seam tests -> pass with unchanged outputs.
3. On the wave commit: `mg_ledger registration-unchanged --base <pre-fold> --head <wave>` -> `OK`, 5 `REGISTRATION-FOLDED` lines; `ctest -R "^governance\.r8_(locator_rows|fold_readers)$"` -> pass.
