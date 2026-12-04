# Contract: decompile overflow lanes (MG-665)

Extends specs/158-mg-158-mgl-decompiler/contracts/decompiler.md.

1. `decompile(c)` keeps every representable note. A note overlapping an earlier kept note of the same pitch in its lane
   goes to the first overflow lane where it does not overlap; new lanes are created as needed.
2. Lane tracks follow all original tracks; each lane: same role/channel/program, notes only, name `<track>_overlap`
   (unique). `DecompileResult::overflowLanes[i] = {name, track}`.
3. Report: one `mgl.decompile.overlap` (severity note) with the moved-note count and the lane names; never "dropped".
4. Inputs without same-pitch overlaps: plan text, report and result fields unchanged.
5. `roundtripProjection(c)` unchanged; `roundtripProjection(c, {keepOverlaps=true})` keeps every note;
   `foldOverflowLanes(compiled, result)` moves lane notes onto their original tracks and removes lane tracks.
6. Property: `roundtripProjection(fold(compile(decompile(c))), lossless) == roundtripProjection(c, lossless)` for the
   supported events of c (filler sections excluded as before).
7. CLI `midigenesis mgl decompile`: exit codes unchanged (0 with warnings or notes).
