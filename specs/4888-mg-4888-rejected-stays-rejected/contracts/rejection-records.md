# Contract: rejection records (MG-4888)

`studio proposals reject ID [--reason TEXT]` appends, in one transaction and with one time:

1. `candidate.rejected`, subject ID: `{"schema":"mg.rejection/1","candidate":ID,"candidate_hash":HASH,"actor":"user",
   "rationale":TEXT}`; the fields and their meaning are those of MG-509.
2. `studio.proposal.rejected`, subject ID: unchanged (MG-688).

Its answer, exit codes and refusals are unchanged. `--dry-run` appends nothing.

Every promotion refuses a version whose newest decision is a rejection of either kind: `ws.promote.rejected`,
"version ID was rejected; reinstate it before promoting it". The kind decides, not the content of the record;
the lists follow the same rule, and a damaged record gives no reason. Restore in the window withdraws it like any other.

`studio proposals list|show|check|accept|reject`: a proposal rejected in the window has state `rejected` and `reason`, if
one was given; after a withdrawal it has state `staged` and no reason.
