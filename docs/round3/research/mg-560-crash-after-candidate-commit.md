# MG-560 Crash after candidate commit: research notes

Registered sources S910 and S911 (added with MG-558); reused S459 (SQLite atomic commit).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S459 | SQLite, Atomic Commit In SQLite | 1; 4.2-4.6 | Once the commit has happened the transaction survives a process crash. | A kill right after the receipt's COMMIT statement ran (still inside the call) keeps the candidate and the pending proposal. | Kill only after the call returned (misses the in-call boundary). | `receiptCommitted` |
| S910 | Microsoft, Terminating a Process | How Processes are Terminated | No code runs after termination. | Nothing can "refresh the view" or retry after the kill; what the reopen shows is what was stored. | Graceful exit. | every slot |
| S911 | Candea and Fox, Crash-Only Software | Abstract | Recovery is the ordinary startup path. | The studio's own reopen must show the stored proposal and offer nothing to resend. | Direct recovery call only. | `reopenInStudio` |

Decisions:

- Both candidate paths are attacked: the provider result stored by the request journal receipt, and the MG-363 role
  candidate stored for a guided-session task (killed before and after the COMMIT of every write transaction of the
  store, counted in a dry run).
- "Without paid regeneration" = transport attempts stay 1, the completed request is not offered for retry, exactly one
  charged request; role candidates create no request at all.
- Findings fixed with regressions: F2, plain request sessions were reported by the startup scan as "could not be read";
  F3, an empty candidate draft branch left by a crash between the store's first and second transaction was not reused,
  so storing the same result again left an extra draft branch.

Limitations:

- Process-kill simulation only (no power cut; MG-351 owner step); scripted results and providers only.
- The MG-454 inbox lists candidates of tasks waiting approval; after the restart rule interrupts a running task the
  candidate appears in the inbox once the person resumes and the role submits the stored result (no new generation).
