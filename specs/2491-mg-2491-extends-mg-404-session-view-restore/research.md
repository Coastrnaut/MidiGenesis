# Research: MG-2491

## R1 Selection encoding
- Decision: optional "selected" key, written only when non-empty.
- Rationale: byte-identical old views; missing key takes the old route.
- Alternatives: bump kViewSessionVersion (rejected: old readers would refuse new views and old views would need migration).

## R2 Where fit-song is decided
- Decision: a core `openingViewport` decision; the GUI keeps `fitSong()` (pianoroll_raster.h:308, timeline_view.h:59) for the FitSong case.

## R3 Testing "restore never touches the music"
- Decision: move the read into `readViewForBranch` and compare head token, version count and decisions before and after on a MemoryWorkspaceStore workspace.

## R4 Resize
- Decision: clamp with caller-given length, rows and viewport size; keeps the core free of widget geometry.
