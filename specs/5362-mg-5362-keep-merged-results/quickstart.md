# Quickstart: MG-5362

Build the target `mg_core_tests`, then with the test token:

`ctest --preset agent-ninja-release -R "^(core\.(parallel_results_kept|full_song_moved_draft|parallel_roles_standalone|parallel_role_context_stale|full_song_standalone)|backlog\.r8_198\.ac01)$"`

Expected: all pass. The last four are unchanged tests (`backlog.r8_198.ac01` runs `edit_transaction_scope_check`); they show that nothing else moved (FR-009). No AI and no network; the store is in memory.

By hand, only for the words: none is needed. W1 and W2 are compared word for word in the two new tests.
