# Contract: tools-off composer run answers (MG-4103)

1. After each tools-off role's answer and before the next request, every proposal of that answer is stored as a
   candidate in the song folder.
2. A storing failure ends the run as failed before the next request; the status names the reason.
3. When the run ends, each proposal is stored once: an answer stored during the run is reused.
4. Proposals become approvable when the run has ended or failed.
5. Reopening after a crash lists the stored candidates, says the run was interrupted, and sends nothing.
