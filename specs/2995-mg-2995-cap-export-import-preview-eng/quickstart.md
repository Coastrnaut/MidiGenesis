# Quickstart: import preview

```powershell
ctest --preset agent-ninja-release -R "^(midi|gui)\.import_preview_lead$"
```

Expected: both pass. By hand: File > Import MIDI, pick a file, choose another lead, watch the Role column, press Import and
compare the roles in the track list.

## Fail check

2026-12-21, on c5ab6b5efd with the choice ignored in `MainWindow`: `gui.import_preview_lead` failed (chosen part not the lead of the opened song). `midi.import_preview_lead` passed, as it should: it tests the library function. A first attempt passed only because `mg_studio_tests` had not been rebuilt; it does not count. Code restored; both pass.
