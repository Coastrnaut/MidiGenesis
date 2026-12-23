# Contract: tools-off composer run answers (MG-4103)

Since 2026-12-23 (MG-4399) this also holds with tools on, unless the run can be resumed from its own records.

1. After each tools-off role's answer and before the next request, every proposal of that answer is stored as a
   candidate in the song folder.
2. A storing failure ends the run as failed before the next request; the status names the reason. The answer that could
   not be stored is reviewed with the others and listed for approval; the status says it is not saved yet, and the
   session's next save (with every later save of the song, and at the next Approve, Reject or Cancel; MG-4399) stores it.
3. When the run ends, each proposal is stored once: an answer stored during the run is reused.
4. Proposals become approvable when the run has ended or failed.
5. Reopening after a crash lists the stored candidates, says the run was interrupted, and sends nothing.
6. An edit of the song during the run: the answer is stored on the version the run started from; approving it is
   refused as stale.
7. A branch change during the run: the run stops before the next request and says the branch changed; the answer in
   flight is listed for approval (as in 2).
8. A new run lists only its own answers; the answers of an earlier run stay in the song as draft versions.
