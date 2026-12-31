# Quickstart: MG-5362

Build the target `mg_core_tests`, then with the test token:

`ctest --preset agent-ninja-release -R "^(core\.(parallel_results_kept|full_song_moved_draft|parallel_roles_standalone|parallel_role_context_stale|full_song_standalone)|backlog\.r8_198\.ac01)$"`

Expected: all pass. The last four are unchanged tests (`backlog.r8_198.ac01` runs `edit_transaction_scope_check`); they show that nothing else moved (FR-009). No AI and no network; the store is in memory.

By hand, only for the words: none is needed. W1 and W2 are compared word for word in the two new tests.

## The same song as before (SC-003)

Run the same test file with two programs: this branch's tip, and a checkout of 6b10a8a7ae (before the change) into which only `tests/workspace/parallel_context/results_kept_check.cpp` of the tip is copied.
Same machine, same build kind. In each:

`ctest --preset agent-ninja-release -V -R "^core\.(parallel_results_kept|full_song_moved_draft)$"`

Expected: the line "the compose without a fault: final hash ..., report sha256 ..." is the same, both values, in both logs. At 6b10a8a7ae both tests are red, and their first failed checks are the missing
candidates and the error of the compose with a moved draft; the line above is printed all the same.
