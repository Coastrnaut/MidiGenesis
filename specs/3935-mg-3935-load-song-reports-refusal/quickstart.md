# Quickstart: MG-3935

Build the targets `mg_core_tests` and `mg_studio_tests` (preset `agent-ninja-release`), then:

```text
ctest --preset agent-ninja-release -R "shell_simple|shell_notifications|test_song_not_replaced|test_document_workspace|test_import|test_failure_class_card|test_session_view_restore|test_simple"
```

Expected: all pass. By hand: open a song folder, lock a track, import a MIDI file. The status bar says that the song was not
replaced and names the track. Then compose; unlock; press "Use the composed song" on the notice.

Planted fault, taken back afterwards: `loadSong` returns ok whatever the folder answers. `fiveCommandsOnALockedSong`,
`failedStoreIsNotImported` and `composedSongIsKept` fail.

The results go to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3935-results.md`.
