# Quickstart (MG-4737)

Build `mg_core_tests`, the workspace and window test programs with the preset `agent-ninja-release`, then run (Qt offscreen):

```powershell
ctest --preset agent-ninja-release -R "mg4737|mg4736" -j 8 --timeout 900
```

Each route has its own test; [contracts/promotion-report.md](contracts/promotion-report.md) holds the expected words.

By hand: change bars 3-4 of a song's chords after an assistant's draft of the bass was stored, then
`midigenesis_ws promote DIR --candidate REV --hash HASH --into main`: the preview names the bass and bars 3-4.
