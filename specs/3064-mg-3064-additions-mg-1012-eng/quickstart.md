# Quickstart: MG-3064

1. The rules on the real tree (no build needed):
   `cmake -DROOT=. -P cmake/repro_policy.cmake` → `repro_policy: OK (11 rules)`.
2. The test with its planted copies, from a configured build tree:
   `ctest --preset agent-ninja-release -R "^build\.repro_(dispatch_policy|manifest)$"` → both pass;
   the log shows one `ok` line per planted case.
3. Open point (a person only): start windows-ci by hand with `repro` ticked; when `repro-release` ends, record its
   `repro/compare.txt` verdict (`EQUAL <n> files` or the DIFF lines) as ledger evidence of MG-3064.
