# Research: MG-2882

## Decision 1: reuse stored candidates for the proposal

- Decision: `ws::saveCandidate(service, targetHead, "partial", preview.staged.merge.proposed, agentRole, reason, scope,
  provider)`; the person approves with `ws::acceptStoredCandidate(person, revision, hash, headToken, label, origin)`.
- Rationale: stored candidates already live on their own draft branch, are refused on main by the service, keep locks
  checked against the base version, and their approval (MG-382) checks the origin branch and the content hash. No new
  storage, no new approval path.
- Alternatives: a new proposal record kind (rejected: a second approval path); acceptSelection by the assistant
  (rejected: only the person accepts).

## Decision 2: checks before writing

- Decision: in order: unsafe preview (`cand.partial.unsafe`), preview hash mismatch (`cand.partial.preview`), target head
  token differs from the preview's staged token (`ws.service.stale`), then the save (which may refuse
  `ws.service.read_only`, `ws.service.locked`).
- Rationale: the same refusals and codes as acceptSelection, so a proposal can never carry what the person could not
  have accepted directly.

## Decision 3: reason text

- Decision: `partial proposal of <candidate> (<candidate hash>): <selection text>; preview <preview hash>` plus the
  caller's reason, clipped to the workspace's reason limit; the scope field is the selection text.
- Rationale: the person sees what part was taken (FR-008); MG-508's decision text uses the same elements.

## Decision 4: planted faults

- Decision: the check runs the same assertions against a function pointer; planted variants (one writes on the target
  branch, one skips the safety check) must each make the assertions fail.
