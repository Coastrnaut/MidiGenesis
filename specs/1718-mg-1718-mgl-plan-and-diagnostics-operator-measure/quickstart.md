# Quickstart: MG-1718

Build: `cmake --build --preset agent-ninja-release --target test_ws_cli_audit_chain mg_core_tests mg_qt_tests`
(through the build token).

Run: `ctest --preset agent-ninja-release -R "audit_chain" --timeout 900`

Expected: `backlog.cap_0262.ac01_audit_chain_detects_edit` passes: an untouched three-row workspace validates `intact`
(exit 0); after the middle row's output tokens are edited in the database, validate reports `broken`, `brokenAt` 2 and an
`audit_chain_broken` problem (validation exit code). Deleted row, edited link and upgraded legacy rows behave as in
[contracts/audit-chain.md](contracts/audit-chain.md).
