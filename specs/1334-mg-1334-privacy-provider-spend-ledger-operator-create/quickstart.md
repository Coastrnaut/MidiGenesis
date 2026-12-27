# Quickstart: MG-1334

Prerequisite: an agent Release build of `mg_evidence` and `mg_evidence_standin_cli` (`agent-ninja-release`).

1. `ctest --preset agent-ninja-release -R "^backlog\.cap_0048\.ac01_run_concurrent_spend_stream_own_ledg$"` → pass: two
   planted streams have four distinct parts; a third stream on a fenced key is refused; a profile naming the other
   lane's ledger is refused `stream_shared_ledger` with nothing written; lock-check reports distinct, exclusive and
   independent locks.
2. `ctest --preset agent-ninja-release -R "^evidence\.run_preflight_selftest$"` → the existing cases plus the five new
   stream cases pass (old route: `stream_unregistered` note only).
3. `ctest -R "^governance\.(interface_index|r6_test_honesty|cmake_script_policy)$"` pass.
No step contacts a provider, reads a key or spends; all streams, profiles and journals are planted under the test's
work folder.
