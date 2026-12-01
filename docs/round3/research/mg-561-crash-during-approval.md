# MG-561 Crash during approval: research notes

Registered sources S910, S912 and S913 (added with MG-558); reused S459 (SQLite atomic commit).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S913 | Mohan et al., ARIES (ACM TODS 1992), bibliographic record | Title and record | Write-ahead-log recovery redoes or undoes whole transactions, never exposing a partial one. | Killing at every statement of the approval must always reopen to exactly the old or exactly the new whole state. | Check only before and after the commit call. | `everyStatementOfTheApproval` |
| S459 | SQLite, Atomic Commit In SQLite | 1; 4.2-4.6 | An uncommitted transaction is rolled back on open; a committed one survives a process crash. | Before the COMMIT statement ran: old; after it ran: new. | - | `everyStatementOfTheApproval` |
| S912 | Zheng et al., Torturing Databases (OSDI 2014) | Abstract | Systematic fault points found ACID violations in every tested database. | Enumerating every statement, not sampling, is required for an all-or-nothing claim; still only for process kills. | Random kill timing (not reproducible). | sweep |
| S910 | Microsoft, Terminating a Process | How Processes are Terminated | No code runs after termination. | The blocked helper cannot finish or roll back anything after the kill. | Graceful exit. | every kill |

Decisions:

- The approval is the person's decision through the MG-454 inbox on a guided-session candidate; a dry run enumerates
  every statement of every write transaction it performs; each is killed before and after it runs, plus once after the
  approval returned.
- Whole states are compared by content hashes and counts (ids differ between runs): head envelope hash, version and
  decision counts, sorted task statuses, the inbox's patch item, locks and locked material.
- No acknowledged loss: the acknowledged kill must show the approval; outcomes along the ordered points are monotonic.

Limitations:

- Process-kill simulation only; no power cut or drive-cache fault (MG-351 owner step).
- ARIES is cited at bibliographic level only; SQLite's own journal provides the atomicity under test.
