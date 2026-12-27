# Quickstart: Paid block end check (MG-1333)

Validation on synthetic blocks only; nothing is sent. The paid block itself is operator-run and never part of this guide.

1. Build the targets (agent slot, through the build token):
   `cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis`
2. Run the targeted tests:
   `ctest --preset agent-ninja-release -R "^(backlog\.cap_0047\.ac01_automate_paid_block_end_check|cli\.factory_endcheck)$"`
   Expected: both pass; the core test prints `factory_endcheck_check: OK`.
3. By hand on a mock block (see contracts/endcheck.md for the codes):
   - `midigenesis factory plan|run --arm mock-arm.json --pool pool.json --run D` with a `mg.factory.mock/1` script;
   - `midigenesis factory endcheck --run D` -> exit 0, `"pass":true`, tally of the cells;
   - swap `cells/001/attempt-1/reply.txt` and `cells/002/attempt-1/reply.txt`, run again -> exit 5,
     `artifacts.hash_mismatch` for cells 1 and 2, the other checks pass.
4. `midigenesis factory endcheck --run D --out D/report.json` -> exit 2 `factory.endcheck_out`, nothing written.
