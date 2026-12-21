# Quickstart: import preview

```powershell
ctest --preset agent-ninja-release -R "^(midi|gui)\.import_preview_lead$"
```

Expected: both pass. By hand: File > Import MIDI, pick a file, choose another lead, watch the Role column, press Import and
compare the roles in the track list.

## Fail check

To be recorded after implementation: the choice ignored; other roles shown than imported.
