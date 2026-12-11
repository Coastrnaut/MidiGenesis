# Open items: MG-1083h

1. **Research review of the native SQLite oracle (slice row: "reviewed before the Python goes").** The native oracle
   governance.workspace_sqlite_oracle_native meets D2 conditions (a) Qt Core/Sql plus test support only
   (governance.r7_test_oracle_allowlist passes with it), (b) hand-written constants and sha256 pins, never product DDL at
   run time, and (d) a planted schema mismatch (FAIL WSO-080) and a planted corruption (FAIL WSO-075, WSO-080) both
   fail. The residual risk research named in D2 remains: writer and reader share Qt's SQLite build, whereas the Python
   oracle reads with Python's own sqlite3 build. Until research rules, tests/scripts/test_workspace_sqlite_oracle.py and
   governance.workspace_sqlite_oracle stay registered unchanged (census: pending MG-1083, map: MG-1083h). After a yes:
   remove the Python file, its registration, its census and map rows, and retarget this oracle's OLD_HARNESS note.
2. **Fault oracle stays Python (D2 condition c).** tests/scripts/test_workspace_fault_oracle.py injects the product's
   statement-hook faults at each SQL statement of one commit; a byte-level fault injector would check torn writes, a
   different property. Converting it is a redesign and needs a new id (research, D2). Its census row stays pending
   MG-1083 and its map row MG-1083h until that id is allotted or the row is reclassified as retained by the lead.
3. Pins must be updated by hand when a migration 0011 lands (WSO-074/WSO-080 fail by design until then).

## Research positions a6 (2026-12-10)

Source: `docs/lab/research-review-audit/agents-1210/a6-r8-1102-1103-1083h-draft.md` section 4 at research/paper
c2b002b01, adopted in `rulings-2026-12-10.md` section 23.

**Native SQLite oracle (item 1).** Research: YES to retiring `tests/scripts/test_workspace_sqlite_oracle.py`, after
three conditions. Status on this branch (2026-12-10, round8/r8-positions-a6):

| # | Condition | Holds? | Evidence |
|---|---|---|---|
| 1 | The Python oracle is run on both planted copies and fails on the same checks (WSO-080; WSO-075/080), logged in `evidence/mutation-log.txt` (C3 (iv)) | No | the mutation log has the Python oracle on the dev fixture only |
| 2 | The reviewer's independent sha256 recomputation of the ten migration texts (LF-normalised `.sql`, a non-product tool) is recorded, with the disclosure "pinned contract constants, a drift alarm" | No | not recorded; it is the reviewer's step |
| 3 | The corruption plant is tied to the page size (header bytes 16-17, start of page 2) or asserts that it changed the file | No | `--plant corrupt` writes 64 x 0xFF at the fixed offset 4096 and asserts nothing about its effect |

None holds, so the Python oracle, its registration, census row (pending MG-1083) and map row (MG-1083h) stay
unchanged; nothing is retired. The residual risk (writer and reader share Qt's SQLite build; the Python oracle reads
with Python's sqlite3 3.49.1) is accepted by research and is to be named in the native file header and the census
reason when the retirement lands.

**Fault oracle (item 2).** Research: redesign as a native judge under a new id (lead allots; cycle-time rule 8, no
reopen of MG-967 or MG-1083h), not a permanent Python exception (CLAUDE.md names only two Python exceptions). The
Python stays a time-limited holdover on the pending list until then. Research amends D2 condition (c), dated: faults
may be injected by the subject's own test-only hook when the property is transactional atomicity; the judge stays
product-free and carries planted partial-state cases.
