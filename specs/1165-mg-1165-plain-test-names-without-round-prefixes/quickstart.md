# Quickstart: validating MG-1165

1. Before: write the sorted name and label baseline and the protected-set hashes into the feature evidence.
2. After: `governance.test_names_plain` passes; the name count equals the baseline minus recorded retirements.
3. `mg_ledger evidence` shows current names beside recorded ones; the manifest resolution report shows unresolved = 0.
4. Protected-set hashes are identical before and after.
