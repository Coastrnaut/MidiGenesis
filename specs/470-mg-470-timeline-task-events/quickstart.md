# Quickstart: MG-470 Timeline task events

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "agentviz_timeline_events|test_task_event_strip" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R agentviz_timeline_events
```

Expected: `agentviz_timeline_events_check: OK` (every-pixel hit oracle, exact scopes, unknown track refused, zero
writes) and the strip test passes (click on a bar and on a marker selects the stored region in the shared selection;
keyboard). See [contract](contracts/timeline-events.md).
