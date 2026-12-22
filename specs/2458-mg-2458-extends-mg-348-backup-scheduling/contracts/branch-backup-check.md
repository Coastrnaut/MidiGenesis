# Contract: mg2458_branch_backup (test program)

Invocation: `mg_qt_tests mg2458_branch_backup ac01|ac02`. Exit 0 and one line `mg2458_branch_backup acNN: OK ...` on
success; nonzero with a `CHECK failed` line on stderr otherwise; usage error: exit 2.

| Case | Must hold | Planted fault it must catch |
|------|-----------|-----------------------------|
| ac01 | 3 due ticks write 3 backups, each listing "idea" with the live head and all of its versions so far. A not-due tick writes none. The restore keeps the "idea" head. The guarded plan keeps the oldest backup (keptUnique >= 1). | MG-348 reverted (no unique-version guard input): the oldest backup is removed. The control plan shows the guard decides. |
| ac02 | The restore as a new workspace leaves live unchanged. The in-song restore adds 1 version equal to S. E stays in history. The other heads are unchanged. One undo gives E's content. | A restore that overwrites the head or drops E fails the E-in-history and undo checks. |

All files are written under a QTemporaryDir; no file outside it is read or written.
