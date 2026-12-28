# Data Model: MG-4704

- **MergeCommitOptions** (`selective_merge.h:221`): `acceptSemantic` (bool), new `promoteRationale` (optional text,
  ≤ 2000 bytes like other rationales). When set the commit records decision kind Promote.
- **ChangeRequest** (`service.h:123`): new `promotedFrom` (optional revision id; Promote decision only): the draft head
  a promotion takes from, checked by MG-2011's refusal in the same save even when it is not a parent.
- **PromotionSummary** (collaborative_mode): `fastForward`, `taken`, `droppedLocked`, `baseRevision`, new `leftOut`
  (list of "<kind>:<identity> (<reason>)", sorted, as `StagedMerge::leftOut` names them).
- **SessionProposalRecord.author** (new, optional): `kind` ∈ {offline_engine, provider, person} (≤ 64 bytes),
  `provider` (≤ 128), `model` (≤ 128), `mock` (bool). Absent in older records. A present but malformed author refuses
  the record with `ws.session.field`.
