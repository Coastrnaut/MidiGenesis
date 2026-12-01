# Data model: MG-507

No schema change. Entities are read models over existing records.

| Entity | Fields | Source |
|---|---|---|
| CandidateSelection | candidate (`rev_...` or 64-hex record hash), expectedHash (envelope hash the person saw; required) | caller |
| SelectedCandidate | revision, hash, branch name, role, provider (optional), record (optional MG-363), recordHash | revision record, metadata, candidate.stored events |
| BranchPromotionReceipt | promotion (MG-388 result), candidate, mainTokenBefore, mainTokenAfter, unchangedBranches, earlierAlternatives; `mainUnchanged()` | computed |
| AlternativeOrigin | branch id/name, candidate, candidateHash, author, role, provider, record/recordHash, decision, actor, promotedAt, versionName, verified, verifyError | candidate.promoted payload (mg.promotion/1, mode alternative) |

Validation: expectedHash must equal the version's envelope hash (`ws.promote.hash`); a record must name the version and
hash (`cand.integrity`); a version must be assistant-authored (`ws.promote.candidate`).
