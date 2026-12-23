# Quickstart: MG-2986

1. Build `mg_core_tests` (agent preset, through the build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.mg2986\.|^core\.workspace_receipt"`.
3. Expected: one landing with an alternate gives 2 pending proposals that both open; the links name each other; a
   lock-changing alternate stores nothing; approving one leaves the other pending; the receipt check is unchanged.
