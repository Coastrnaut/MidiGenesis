# Quickstart: verify MG-896

1. Build Release (agent preset) and run
   `ctest --preset agent-ninja-release -R "^cli\.r6_consent_single_store$"`: CLI→window and window→CLI reads, both
   migrations, planted no-consent song, cross-song refusal, damaged store, revoked grant not re-imported, concurrent
   recorders.
2. Run the existing consent and parity tests:
   `ctest --preset agent-ninja-release -R "consent|r6_studio_provider|r6_cli_parity|r6_parity"`.
3. By hand: set `MIDIGENESIS_CONSENT_STORE` to a scratch file, create a project, run
   `midigenesis_ws studio consent record --project P --scope mock --i-agree --json`, then
   `studio consent show --project P --json` shows `recorded: true` and the store file holds one song grant with no
   secret or prompt text.
