# MG-491 Optional encrypted transcripts - evidence

Worktree agent run, 2026-11-30, on top of the MG-490 commit. Light-check policy: no Debug build or Debug tests here.

- `configure-red.log`, `red-phase-build.log`: `transcript_vault_core_check` failed to link (LNK2019 for every
  `TranscriptVault` member) after the tests, migration 0004, the storage-port additions and the DPAPI cipher were in
  place and before `src/workspace/transcripts.cpp` existed. (The first configure attempt failed on a duplicate test
  target, because tests/qt is globbed. The registration was corrected before the red log was taken.)
- `configure.log`, `build-release.log`: Release build of the whole tree, /W4 /WX, -j 16, 0 warnings.
- `ctest-release-targeted.log`: 24/24 - new `core.transcript_vault_standalone` and `test_transcript_dpapi`, plus the
  MG-485/MG-490 suites, the schema, identity, service, writer and SQLite adapter suites with both Python oracles (four
  migrations), factory, entry points and governance checks. The first run failed one vault check: the size refusal ran
  after the re-redaction refusal, so a 1 MiB test text was reported as unredacted. The vault now checks size first, and
  the log is from the rerun after that fix.
- `ctest-governance-docs.log`: `^(governance|docs)\.`.
- `core-configure.log`, `core-build.log`, `core-ctest.log`: Qt-free core preset (Debug).
- `research-check.log`, `arch-check.log`, `workspace-access-check.log`: script runs.
- User-profile path prefixes in the logs were replaced with `%USERPROFILE%`.

What the DPAPI test shows on this host (current Windows user): round trip; another entropy, a blob protected under
another entropy and a corrupted blob all fail; the marker text never appears in the workspace files; a 32-byte slice
of the ciphertext is present at rest and absent after delete and close (secure_delete). A second Windows account was
not available. Cross-account decryption failure is the documented DPAPI behaviour (S454/S533), and checking it is an
owner-only step that was not performed here.
