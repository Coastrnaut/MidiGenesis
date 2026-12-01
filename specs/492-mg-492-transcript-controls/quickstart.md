# Quickstart: MG-492 validation

1. `ctest --preset windows-msvc-release -R test_transcript_controls` (offscreen QtTest): default off; apply 14 days;
   list shows metadata without any decryption; delete selected (confirm yes), declined confirm deletes nothing,
   delete expired, delete all; afterwards versions, history, the candidate, audit rows and stored music are intact;
   every control is keyboard reachable with an accessible name; the info text names encryption, portability, export
   exclusion and residual copies.
2. `ctest --preset windows-msvc-release -R "core.transcript_vault_standalone|governance\.(workspace_access|ux)"`.
3. Core-only: `ctest --preset windows-msvc-core-debug -R transcript`.

No real provider and no network are involved.
