# Data model: MG-455 Proposal detail

## CandidateRationale (stored)
candidate (record hash), source result|native_engine, summary (<= 2000 bytes, newline/tab allowed, no other control
characters), findings (<= 64; track <= 64 bytes, bar >= 1, message 1..500 bytes single line). Blob kind candidate,
schema `mg.candidate.rationale/1`; event `candidate.rationale` {schema, candidate, record} subject = task id. One per
candidate (identical repeat is a no-op; different content refused).

## ProposalDetail (read model)
candidate, task, role, roleTitle, providerProfile, model, mock, source label, base/candidate revision, base token,
candidate branch, createdAt, stale, hashesVerified, rationale?, changes[] (kind, id?, track, before?, after?, bar, beat,
text), changedRegion (fromTick, toTick, fromBar, toBar, tracks), footprint, metricsAvailable, metrics[] (id, base?,
candidate?), audit[] lines.
