# Quickstart: check MG-3556

Build through the build token, then:

```text
ctest --preset agent-ninja-release -R "release_velocity|import|smf|golden|regression|pins"
```

Expected: `core.release_velocity_round_trip` prints `release_velocity_check: OK`:

1. A file with note-offs 20, 110 and 64, read with the keep option: release velocities 20, 110 and none; the lost count is 0.
2. The same file without the option: no release velocities; the lost count is 2 (as today).
3. A note moved and transposed keeps 20; the song saved and opened again keeps 20 and 110.
4. Exported: the note-offs carry 20, 110 and 64.
5. A song without release velocities: the stored notes have eight values and the export ends every note with 64.
