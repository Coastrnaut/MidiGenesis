# Quickstart: anchor notes in MGL

```powershell
ctest --preset agent-ninja-release -R "^backlog\.cap_0180\.mgl_anchor_notes_kept$"
midigenesis mgl validate tests/fixtures/mgl/mg3812/anchors.mgl
```

Expected: `mgl_anchor_notes_check: OK`, and a valid plan. Syntax and refusals: [contracts/anchor.md](contracts/anchor.md).

## Fail check

To be recorded after implementation: an anchor moved; an anchor dropped; anchors ignored (the engine plays); a bad anchor accepted; a song
without anchors changed.
