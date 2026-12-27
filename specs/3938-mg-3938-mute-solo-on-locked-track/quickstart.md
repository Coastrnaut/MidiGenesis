# Quickstart: MG-3938

Build the targets `mg_core_tests` and `mg_studio_tests` (preset `agent-ninja-release`), then:

```text
ctest --preset agent-ninja-release -R "lock_rule|test_track_mixer|test_track_manager_panel|workspace_service|workspace_document_bridge|workspace_autosave"
```

Expected: all pass. By hand: open a song folder, lock a track, mute it in the mixer, wait a second, close and open the folder. The track is
still muted and still locked. Undo brings its sound back.

Planted faults, taken back afterwards:

1. `StudioDocument` does not set the bridge to `Allowed`: the folder cases of the three panel tests fail.
2. `DocumentBridge::approve` passes `Allowed` and the service accepts it for approvals: the cases for other writers fail.

The results go to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3938-results.md`.
