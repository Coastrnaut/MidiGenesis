# Contract: revision request (`midigenesis/orchestration/revision_request.h`, namespace `mg::orch`)

- `previewRevisionPayload(song, spec)` — orch.revision.text, orch.revision.region, orch.annotation.record,
  orch.preference.record, cand.*. Read-only.
- `saveRevisionRequest(song, ids, spec, actor, at)` — orch.revision.not_permitted, ws.service.read_only,
  orch.revision.text, orch.revision.region, orch.revision.edit, orch.revision.profile, cand.*, ws.store.*.
- `applyOfflineRevision(song, ids, requestId, actor, at)` — orch.revision.unknown, orch.revision.route,
  orch.revision.done, orch.revision.not_permitted, ws.service.read_only; validation refusals become a refused outcome.
- `beginRevisionDispatch(song, ids, requestId, consentConfirmed, acknowledgeCharged, actor, at)` —
  orch.revision.not_permitted, orch.revision.unknown, orch.revision.route, orch.revision.done, orch.revision.uncertain,
  orch.revision.consent, orch.revision.session, orch.revision.payload, ws.service.read_only, ws.store.*.
- `finishRevisionDispatch(song, ids, dispatch, reply, at)` — orch.revision.unknown, orch.revision.dispatch,
  ws.service.read_only; reply errors and validation refusals become failed / refused outcomes.
- `revisionRequests(song, task)`, `loadRevisionRequest(song, id)` — from records only; orch.revision.record on damage.
- Nothing here opens a network connection or writes the parent, the base or main.
