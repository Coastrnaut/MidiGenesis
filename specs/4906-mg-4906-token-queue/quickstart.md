# Quickstart: MG-4906

The tests use token folders of their own; the real tokens are not touched. No build is needed, only a configured tree.

```text
ctest --preset agent-ninja-release -R "^governance\.build_token" --timeout 900
```

Expected: `governance.build_token_queue` (14 cases), `governance.build_token`, `governance.build_token_pools` and
`governance.build_token_reserve` pass.

State on 2026-12-25: the build engineer ran the four scripts of the first version (a74aec519e) directly with `cmake -P`, all green
(10 cases in 103 s; 20, 24 and 20 results). No run of the 14 cases at 206f9ed506 through CTest is named yet.

Faults that must turn the test red:

| Fault | Red case | Seen red |
|---|---|---|
| the wrapper without the line | 1, earlier_caller_first | yes |
| a dead caller still counts | 2, others_do_not_block | yes |
| a waiting caller doesn't renew its ticket | 10, ticket_renewed | yes |
| the lock file is not used | 11, place_kept_after_kill | yes |
| a failed rename ends the line | 13, ticket_open_elsewhere (Windows only) | yes |

After the roll-out (SC-004): in waits.log of an evening, look for a caller that began to wait later and got a token first. Leave out
the critical-path folder and folders with an older copy.
