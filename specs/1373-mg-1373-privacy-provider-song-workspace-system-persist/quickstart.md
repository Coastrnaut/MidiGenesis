# Quickstart: A reply saved before a crash is recovered without a resend (MG-1373)

Planted routes and planted folders only; no model, program or connection.

1. Build: `cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests` (agent slot, through the build token).
2. Run: `ctest --preset agent-ninja-release -R "^backlog\.cap_0087\.ac01_reconcile_dispatched_request_crash_r$"`
   Expected line: `factory_reply_recovery_check: OK`.
3. What it shows (contracts/reply-receipt.md):
   - crash after the reply (`failWriteAt = 2`), then a second run: cell 1 reads `replied`, code
     `factory.recovered_from_disk`, the route counted one send for cell 1, `reply.txt` bytes unchanged, record unchanged,
     spend so far unchanged and at the worst case for cell 1;
   - crash before any reply (planted `sending` record): `uncertain`, `factory.runner_gone`, `spend` `unknown_at_bound`,
     no send;
   - six planted mismatches (run, cell, attempt, request, reply bytes, route) each refused with their reason, no send;
   - `failReceiptWrite` plus `failWriteAt = 2`: one `receipt_unsaved` event and the cell ends uncertain (old route).
4. Regression: `ctest -R "^(core\.factory_(run|watch|drills)|cli\.factory_cells)$"`.
