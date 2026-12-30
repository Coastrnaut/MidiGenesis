# Contract: rejection records

## Written

| Action | Records, in one transaction |
|---|---|
| Reject in Candidate decisions | `candidate.rejected` (unchanged) |
| Reject in the approval inbox | the task's move, `candidate.rejected`, the decision and `mode.decision` |
| Reject in the composer session | `candidate.rejected`; afterwards the session state |
| `studio proposals reject` | as in MG-4888 |
| Restore | `candidate.reinstated` (unchanged) |

Payload of `candidate.rejected`: schema `mg.rejection/1`, unchanged: candidate, candidate_hash, record (left out when unknown), actor, rationale.
An inbox rejection of a version that is already rejected writes no second `candidate.rejected`.

## Read

The reader takes `candidate.rejected`, `candidate.reinstated`, `studio.proposal.rejected`, `mode.decision` with choice `reject`, and
the state `composer.session` in the newest checkpoint of each branch. Readers: Candidate decisions, the approval inbox, the promotion
check (`ws.promote.rejected`), the clean-up's mark, and `studio proposals`.

## Refusals

| Code | When |
|---|---|
| `cand.reject.already` | reject when rejected |
| `cand.reject.not_rejected` | Restore when open |
| `ws.promote.rejected` | promotion of a rejected version |

## Text

No new sentence. When the composer session can't store the record, the sentences of MG-1590 stand ("could not be saved").
