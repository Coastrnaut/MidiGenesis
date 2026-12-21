# Quickstart: anchor notes in MGL

```powershell
ctest --preset agent-ninja-release -R "^backlog\.cap_0180\.mgl_anchor_notes_kept$"
midigenesis mgl validate tests/fixtures/mgl/mg3812/anchors.mgl
```

Expected: `mgl_anchor_notes_check: OK`, and a valid plan. Syntax and refusals: [contracts/anchor.md](contracts/anchor.md).

## Fail check

Done 2026-12-21. Each fault was put into the code, the test failed, and the code was restored.

| Fault | What the test said |
|---|---|
| every anchor 120 ticks later (compiler.cpp) | `CHECK failed: keeps(chorus, anchors)` |
| the last anchor left out (compiler.cpp) | `CHECK failed: keeps(chorus, anchors)` |
| anchors ignored, the engine plays (arrangement.cpp) | `CHECK failed: keeps(chorus, anchors)` |
| a pitch above the range accepted (arrangement.cpp) | `expected mgl.sem.range at /tracks/0/overrides/0/anchors/1, line 8` |
| blocks without anchors treated as anchored (arrangement.cpp) | `r2-example-override-theme: other bytes than recorded` |

With the first test plan the second fault was seen only by the second plan of the test: its last anchor was a note that the melody
chose by itself. The anchor is now F#5, outside the key.
