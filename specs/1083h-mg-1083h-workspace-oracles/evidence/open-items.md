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
