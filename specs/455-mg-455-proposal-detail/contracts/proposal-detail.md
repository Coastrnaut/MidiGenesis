# Contract: proposal detail (`midigenesis/orchestration/proposal_detail.h`, namespace `mg::orch`)

- `Result<CandidateRationale> recordCandidateRationale(song, ids, rationale, at)` — orch.rationale.text,
  orch.rationale.exists, cand.* (unknown candidate), ws.service.read_only, ws.store.*.
- `Result<std::optional<CandidateRationale>> candidateRationale(song, recordHash)`.
- `Result<ProposalDetail> proposalDetail(song, recordHash)` — cand.*, ws.blob.*, ws.service.*; stores nothing.
- Constants `kRationaleHeading` ("Summary supplied with the result") and `kRationaleDisclaimer`.
- `ProposalDetail::text()` never contains "chain of thought", "thinking", "thought process" or "reasoning trace".
