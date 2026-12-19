# Quickstart: MG-1637

Build: `mg_core_tests midigenesis_ws` (agent-ninja-release, through the build token).

Run: `ctest --preset agent-ninja-release -R "^(backlog\.cap_0229\.ac02_|cli\.ws_reference_usage$|core\.workspace_service$)"`

Expected: `licence_declaration_check: OK`. The check records two declarations, reads them back from the newest
version, saves and reloads a .mgproj, writes and reads composition JSON, exports a bundle and reads the manifest,
round-trips the portable archive, edits notes and finds the declarations kept, and sees every refusal store nothing.
