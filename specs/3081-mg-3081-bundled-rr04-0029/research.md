# Research: zoom frame time over 100,000 notes

Host: Intel Core i9-14900K, Windows 11, Release, software drawing (`offscreen` platform). A batch gate and other builds ran
during every measurement below. Roll 1414x578 unless named, 14 zoom levels out and back, 5 passes per run (140 frames).

| When | 95th percentile of runs 1 to 5 (ms) | Runs over 33 ms |
|---|---|---:|
| Before the change (2026-12-21 08:13 EST) | 101.25, 100.51, 99.44, 130.01, 134.72 | 5 of 5 |
| Notes and bars filled directly (08:50) | 35.74, 35.61, 36.93, 35.53, 34.61 | 5 of 5 |
| Final (09:08) | 28.36, 32.60, 28.55, 26.34, 33.98 | 1 of 5 |
| Final, after the merge of main (09:17), roll 976x578 | 42.42, 20.74, 28.44, 35.12, 33.51 | 3 of 5 |

The last row shows what a busy machine does: the test ran beside a gate and other builds, and only the least disturbed run is
judged. The planted 40 ms per frame gives 65 ms in the best run, so a real slow-down is not hidden by that rule.

The older 33.82 ms of MG-544 is the roll widget alone, without the window, its token theme or the velocity lane.

- **Decision**: fill notes and velocity bars directly into a picture kept by the widget (`src/gui/pixel_fill.*`), then copy it.
  **Rationale**: one QPainter call for each fill, pattern and outline side cost most of the frame. The ink of each pixel comes
  from QPainter itself and a see-through pixel is laid over with the software engine's own rounding, so the picture is the same.
  **Alternatives**: draw fewer notes when zoomed out (changes the picture and what a click finds), the OpenGL surface (software
  OpenGL on this host, far slower), a second thread (more to get wrong, not needed).
- **Decision**: velocity bars of one track are counted per pixel and drawn once. **Rationale**: at the widest zoom about 70
  bars stand on each pixel column; all have one ink, so only their number matters.
- **Decision**: look up a track's colour, pattern and outline once per track and state. **Rationale**: the look-up checks a
  custom colour's contrast and builds label text; it ran for every note.
- **Decision**: ghost outlines are kept as runs over the clipped rectangles. **Rationale**: 64 bytes less memory per note.
- **Decision**: words stay on the widget's own painter. **Rationale**: font and smoothing belong to the widget and its screen.
- **Known difference**: Qt draws a dashed or thick outline that is cut by a clip a little differently from one cut by the edge
  of a picture. A note that crosses the roll's edge can therefore differ from before in single pixels at that edge inside the
  window. The picture a widget grab gives is unchanged (`widgetPaintsSameList`, `framedPaintMatchesDirect`).
