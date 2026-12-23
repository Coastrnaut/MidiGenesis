# Quickstart: MG-1789

1. Build mg_core_tests (agent preset, build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0301\.ac02_revision_note_diff_exact$|^core\.r6_studio_branch$|^governance\.r6_cli_parity"`
3. Expected: `revision_note_diff_check: OK`; the branch check and parity checks unchanged.
