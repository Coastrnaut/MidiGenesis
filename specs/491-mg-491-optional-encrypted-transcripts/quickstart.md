# Quickstart: MG-491 validation

1. `ctest --preset windows-msvc-release -R core.transcript_vault_standalone` - default off, re-redaction refusal,
   failing cipher stores nothing, expiry and purge, delete keeps audit rows, list never decrypts (test cipher only).
2. `ctest --preset windows-msvc-release -R test_transcript_dpapi` - real DPAPI for the current user: round trip, other
   entropy fails, foreign and corrupted blobs fail; the vault on a real workspace file: no marker in any file, reopen
   decrypts, after delete and close the ciphertext bytes are gone from the files.
3. `ctest --preset windows-msvc-release -R "workspace_schema|workspace_sqlite"`; core-only `ctest -R transcript`.

Owner-only (not automated): open a transcript from a second Windows account and confirm it fails.
