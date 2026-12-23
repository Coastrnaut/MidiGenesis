# Contract: edited candidate (core)

`Result<StoredCandidate> storeEditedCandidate(WorkspaceService&, IdGenerator&, const TaskActor& actor, std::string_view originalRecordHash, const Composition& edited, UtcTime at)`
- Person only (`orch.guided.not_permitted` for agent or system).
- Original must be a stored, verified, undecided candidate of a task in `waiting_approval` (`cand.edit.not_waiting`).
- Validates like an ingested result (`cand.edit.invalid`) and checks locks against the base (`cand.edit.lock`).
- Writes one person version on the original's draft branch and one record with `edited_from`; never touches main or the target branch.
- Identical content: returns the original, `created = false`.
- Original given as an edit: the call edits the role's own candidate it names (`edited_from` always names the original role candidate).
- Discard: `rejectCandidate` (MG-509) on the edited record by the person, rationale "edit discarded"; no version, no task move, no decision event.

`GuidedMode::decidePatch` accepts an edited record hash; on approve the decision event carries `edited_from`. Stale base → `ws.service.*` refusal, nothing stored.

Replay: records and events without `edited_from` load and decide exactly as in MG-367.
