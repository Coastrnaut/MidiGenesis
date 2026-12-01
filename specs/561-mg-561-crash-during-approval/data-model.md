# Data model: MG-561 Crash during approval

| Whole state | Head content | Versions | Decisions | Task statuses | Inbox |
|---|---|---|---|---|---|
| old | acknowledged envelope hash | acknowledged | acknowledged | acknowledged | 1 patch item with the candidate record hash |
| new | candidate envelope hash | dry-run done value (old + 1) | dry-run done value | dry-run done value | no patch item |

Locks and locked material must equal the acknowledged ones in both states.

Helper lines: `ACK <json>` (fingerprint + candidate, newEnvelopeHash, session), `STMT <tx> <stmt> <verb>` and `DONE
<json>` (dry run), `READY kill|ack <json>`.
