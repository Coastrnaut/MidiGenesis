# Data model: MG-388 Candidate promotion

No schema change. Existing rows and events:

- **branches**: one new row (kind `alternative`, head = forked_from = candidate version).
- **decisions**: one `promote` row (base = candidate's first parent, result = candidate) for an alternative; for an
  accepted patch the commit's `promote` decision (base = target head, result = the new version).
- **events**: `branch.created` (source `{"candidate": <rev>}`), optional `version.named`, `candidate.promoted`
  (subject = candidate version) with payload `{schema: "mg.promotion/1", mode: "alternative", candidate, candidate_hash,
  record?, branch, decision, version_name?}`.

In memory: **PromotionRequest** {candidate (rev id), candidateHash (64 hex), alternativeName (1..128 bytes, unique
ignoring ASCII case), versionName (optional, MG-380 rules), rationale (<= 2000 bytes), recordHash (optional, 64 hex)};
**PromotionResult** {branch, decision, event, name?, candidate, candidateHash}; **StagedPromotion** {candidate,
candidateHash, author, provider?, StagedMerge}; **CandidateVersion** {revision, branch, hash, role, provider?,
summary} for listing.
