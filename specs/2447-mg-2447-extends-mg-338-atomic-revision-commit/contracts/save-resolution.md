# Contract: lost save resolution (mg_core, `midigenesis/workspace/save_resolution.h`)

```text
Result<LostSaveResolution> resolveLostSave(WorkspaceService& service, const LostSaveQuery& query, SaveTracker& tracker)
```

1. If `tracker.view().state != Failed`: return `{nothing_to_resolve, head absent, statusChanged false}`; no read.
2. Read `service.snapshot(query.branch)`. A read error is returned as is (`ws.service.branch`, `ws.blob.*`,
   `ws.envelope.*`, `ws.store.*`); the status is unchanged.
3. If the head token equals `query.baseToken`: `not_persisted`.
4. If the head token's content hash equals `query.intendedEnvelopeHash`, its sequence is greater than the base
   sequence, the head has at least one parent, and `service.snapshotAt(firstParent)` has exactly `query.baseToken`:
   `persisted`; `tracker.confirmedFromReadBack(head token)`.
5. Otherwise `diverged` (a failed parent read also counts as diverged, never as persisted).

Never writes, retries or resends. Thread-safety as SaveTracker.

## SaveTracker addition

```text
void confirmedFromReadBack(RevisionToken token);  // Failed -> Saved, confirmedByReadBack = true, commits + 1
```

Valid only from Failed; from any other state it does nothing. `committed()` clears `confirmedByReadBack`.

## Tests

| Test | Program | Prints |
|------|---------|--------|
| backlog.r8_174.ac01 | mg_qt_tests mg2447_atomic_components ac01 | `mg2447_atomic_components ac01: OK` |
| backlog.r8_174.ac02 | mg_qt_tests mg2447_atomic_components ac02 | `mg2447_atomic_components ac02: OK` |
| backlog.r8_174.ac03 | mg_qt_tests mg2447_atomic_components ac03 | `mg2447_atomic_components ac03: OK` |
| core.mg2447_lost_save | mg_core_tests mg2447_lost_save_check | `mg2447_lost_save_check: OK` |
