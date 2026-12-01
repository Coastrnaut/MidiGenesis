# Data model: MG-363 Candidate storage

## Candidate record (blob kind `candidate`, canonical JSON, schema `mg.candidate/1`)

| Field | Rule |
|---|---|
| schema | `mg.candidate/1` |
| task | `tsk_` id (non-null) |
| role, providerProfile, model | labels: role 1..32, profile 1..64 (`offline` or opaque id), model <= 128 bytes |
| mock | bool |
| baseRevision / baseToken | revision id and `w1-<seq>-<hash>` token the result was prepared against |
| candidateRevision / candidateBranch / candidateHash | the MG-329 draft version and its envelope hash |
| resultHash | MG-362 `notePatchHash` |
| patchHash | blob hash of the canonical patch (kind `patch`) |
| evaluation | `{"added","removed","modified","footprint":[...],"metrics":{"base":{id:value|null},"candidate":{...}},"metricsAvailable"}` |
| createdAt | UTC milliseconds |

## Event `candidate.stored`

subject = task id; payload `{"schema":"mg.candidate.event/1","record":<record hash>,"candidateRevision","resultHash"}`.

## Identity and idempotency

A task's candidate is identified by (baseRevision, resultHash); storing it again returns the existing record.
