# Contract: mg2458_branch_backup (test program)

Invocation: `mg_qt_tests mg2458_branch_backup ac01|ac02`. Exit 0 and one line `mg2458_branch_backup acNN: OK ...` on
success. Nonzero with a `CHECK failed` line on stderr otherwise. Usage error: exit 2.

| Case | Must hold | Planted fault it must catch |
|------|-----------|-----------------------------|
| ac01 | 3 due ticks write 3 backups, each listing "idea" with the live head and all of its versions so far. A not-due tick writes none. The restore keeps the "idea" head. The guarded plan keeps the oldest backup (keptUnique >= 1). | Control plan with the version still live: the oldest backup is removed. This shows the guard decides. |
| ac02 | The restore as a new workspace leaves live unchanged. The in-song restore adds 1 version equal to S. E stays in history. The other heads are unchanged. One undo gives E's content. | The ledger plant "MG-348 behaviour reverted" would make the restore overwrite the head or drop E. Checked by E in history and by the undo. |

All files are written under a QTemporaryDir. No file outside it is read or written.
