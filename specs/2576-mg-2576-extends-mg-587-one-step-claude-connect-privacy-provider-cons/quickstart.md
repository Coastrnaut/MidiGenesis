# Quickstart: MG-2576

Build `mg_core_tests` (agent-ninja-release) and run:

```text
ctest --preset agent-ninja-release -R "^backlog\.r8_303\.ac0[12]$"
```

Expected: `mg2576_connect_reopen_check reopen: OK` and `... flow: OK`; each mode prints its planted reverted decision as
`planted fault (...): caught`. See [contracts/connect-reopen.md](contracts/connect-reopen.md).
