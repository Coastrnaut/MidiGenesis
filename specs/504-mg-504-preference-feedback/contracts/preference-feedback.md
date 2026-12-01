# Contract: preference feedback (`midigenesis/orchestration/preference_feedback.h`, namespace `mg::orch`)

- `recordPreference(song, ids, input, actor, at)` — orch.preference.not_permitted, ws.service.read_only,
  orch.preference.same, orch.preference.task, orch.preference.reason, cand.*, ws.store.*.
- `resetPreferences(song, ids, task, actor, at)` — orch.preference.not_permitted, ws.service.read_only,
  orch.preference.noop, ws.store.*.
- `activePreferences(song, task)`, `preferenceResets(song, task)` — orch.preference.record on damaged records.
- `preferenceSummary(song, task, fitOptions)` — tallies + `pref::PreferenceFit`; pref.* errors.
- No function writes a revision, branch, candidate, annotation, task, decision or proposal, or contacts a provider.
