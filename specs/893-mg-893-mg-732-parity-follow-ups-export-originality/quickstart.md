# Quickstart: MG-893

From the slot root, after a Release build (agent-ninja-release):

1. `ctest --preset agent-ninja-release -R "cli\.r6_studio_export_originality|cli\.r6_parity_golden|governance\.r6_cli_parity|cli\.r6_parity_execute|cli\.r6_studio_repeat_identity|r6_studio_action_audit"`
   - expected: all pass; golden prints `GOLDEN export ... equal`; the map check prints `audit_disagreements=10`.
2. Regenerate after map edits: `mg_core_tests r6_cli_parity_check map <root> --write`; the audit with
   `studio_action_audit.cmake MODE=write`; the CLI docs with the catalog generator used by MG-889 (T007).
3. Manual: `midigenesis_ws studio export --format mid --out X --originality-screen --input song.mgproj` exits 2.
